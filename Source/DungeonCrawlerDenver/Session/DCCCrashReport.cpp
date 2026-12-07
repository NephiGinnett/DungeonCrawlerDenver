#include "Session/DCCCrashReport.h"

#include "Session/DCCBuildStamp.h"
#include "Session/DCCSession.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace DCCCrashReport
{
	namespace
	{
		bool GArmed = false;
		bool GPending = false;
		bool GSending = false;
		FString GLogPath;     // the crashed run's log
		FString GDumpPath;    // its minidump, if the engine wrote one
		FString GSummary;     // the error line
		FString GErrorBlock;  // a few lines of the error and callstack, for the Discord message itself

		FString MarkerPath() { return FPaths::ProjectSavedDir() / TEXT("DCCRunning.txt"); }

		/** The newest rotated log: the run before this one. */
		FString NewestBackupLog()
		{
			TArray<FString> Files;
			const FString Dir = FPaths::ProjectLogDir();
			IFileManager::Get().FindFiles(Files, *(Dir / (FString(FApp::GetProjectName()) + TEXT("-backup-*.log"))), true, false);
			FString Best;
			FDateTime BestTime = FDateTime::MinValue();
			for (const FString& Name : Files)
			{
				const FString Path = Dir / Name;
				const FDateTime When = IFileManager::Get().GetTimeStamp(*Path);
				if (When > BestTime)
				{
					BestTime = When;
					Best = Path;
				}
			}
			return Best;
		}

		/** The newest crash folder's minidump written after the marker, if any. */
		FString DumpAfter(const FDateTime& Since)
		{
			const FString Root = FPaths::ProjectSavedDir() / TEXT("Crashes");
			TArray<FString> Dirs;
			IFileManager::Get().FindFiles(Dirs, *(Root / TEXT("*")), false, true);
			FString Best;
			FDateTime BestTime = Since;
			for (const FString& Name : Dirs)
			{
				const FString Dump = Root / Name / TEXT("UEMinidump.dmp");
				const FDateTime When = IFileManager::Get().GetTimeStamp(*Dump);
				if (When != FDateTime::MinValue() && When > BestTime)
				{
					BestTime = When;
					Best = Dump;
				}
			}
			return Best;
		}

		/** Reads the crash out of a log: the error line and the lines after it. False when the run did not crash. */
		bool FindCrash(const FString& CrashedLog, FString& OutSummary, FString& OutBlock)
		{
			FString Text;
			if (CrashedLog.IsEmpty() || !FFileHelper::LoadFileToString(Text, *CrashedLog))
			{
				return false;
			}
			static const TCHAR* Signs[] = { TEXT("=== Critical error: ==="), TEXT("Fatal error:"), TEXT("Unhandled Exception:"), TEXT("Assertion failed:") };
			int32 At = INDEX_NONE;
			for (const TCHAR* Sign : Signs)
			{
				const int32 Found = Text.Find(Sign, ESearchCase::CaseSensitive);
				if (Found != INDEX_NONE && (At == INDEX_NONE || Found < At))
				{
					At = Found;
				}
			}
			if (At == INDEX_NONE)
			{
				return false;
			}
			TArray<FString> Lines;
			Text.Mid(At, 6000).ParseIntoArrayLines(Lines);
			OutBlock.Reset();
			OutSummary.Reset();
			for (const FString& Raw : Lines)
			{
				// Drop the "[2026.12.05-00.38.09:123][456]LogWindows: Error: " prefix.
				FString Line = Raw;
				int32 Colon = INDEX_NONE;
				if (Line.StartsWith(TEXT("[")) && Line.FindChar(TEXT(']'), Colon))
				{
					Line = Line.Mid(Colon + 1);
					if (Line.StartsWith(TEXT("[")) && Line.FindChar(TEXT(']'), Colon))
					{
						Line = Line.Mid(Colon + 1);
					}
				}
				Line.ReplaceInline(TEXT("LogWindows: Error: "), TEXT(""));
				// The engine's "[File:D:\build\...\UnrealEngine.cpp] [Line: 11596]" tells a player nothing: keep the words.
				for (const TCHAR* Tag : { TEXT("[File:"), TEXT("[Line:") })
				{
					const int32 Open = Line.Find(Tag);
					const int32 Close = Open != INDEX_NONE ? Line.Find(TEXT("]"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open) : INDEX_NONE;
					if (Close != INDEX_NONE)
					{
						Line.RemoveAt(Open, Close - Open + 1);
					}
				}
				Line.TrimStartAndEndInline();
				if (Line.IsEmpty() || Line.Contains(TEXT("=== Critical error")))
				{
					continue;
				}
				if (OutSummary.IsEmpty() && Line.Len() > 14)
				{
					OutSummary = Line.Left(200);
				}
				if (OutBlock.Len() + Line.Len() > 1400)
				{
					break;
				}
				OutBlock += Line + TEXT("\n");
			}
			if (OutSummary.IsEmpty())
			{
				OutSummary = TEXT("The game crashed.");
			}
			return true;
		}

		void AppendUtf8(TArray<uint8>& Body, const FString& Text)
		{
			const FTCHARToUTF8 Utf8(*Text);
			Body.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
		}

		void AppendFile(TArray<uint8>& Body, const FString& Boundary, int32 Index, const FString& FileName, const TArray<uint8>& Bytes)
		{
			AppendUtf8(Body, FString::Printf(TEXT("--%s\r\nContent-Disposition: form-data; name=\"files[%d]\"; filename=\"%s\"\r\nContent-Type: application/octet-stream\r\n\r\n"),
				*Boundary, Index, *FileName));
			Body.Append(Bytes);
			AppendUtf8(Body, TEXT("\r\n"));
		}
	}

	void Startup()
	{
		if (GIsEditor || IsRunningCommandlet() || GArmed)
		{
			return;
		}
		GArmed = true;

		const FString Marker = MarkerPath();
		if (IFileManager::Get().FileExists(*Marker))
		{
			const FDateTime Since = IFileManager::Get().GetTimeStamp(*Marker);
			const FString Log = NewestBackupLog();
			FString Summary, Block;
			if (FindCrash(Log, Summary, Block))
			{
				GPending = true;
				GLogPath = Log;
				GDumpPath = DumpAfter(Since);
				GSummary = Summary;
				GErrorBlock = Block;
				UE_LOG(LogTemp, Warning, TEXT("[DCC Crash] Last run crashed: %s (log %s, dump %s)"), *GSummary, *GLogPath, GDumpPath.IsEmpty() ? TEXT("none") : *GDumpPath);
			}
		}

		FFileHelper::SaveStringToFile(DCCBuildStamp::Get(), *Marker);
		FCoreDelegates::OnPreExit.AddStatic(&CleanExit);
	}

	void CleanExit()
	{
		if (GArmed)
		{
			IFileManager::Get().Delete(*MarkerPath(), false, true, true);
		}
	}

	bool HasPending() { return GPending; }
	bool IsSending() { return GSending; }
	FString PendingSummary() { return GSummary; }

	void Dismiss()
	{
		GPending = false;
	}

	void Send(TFunction<void(bool, const FString&)> Done)
	{
		FString Webhook;
		GConfig->GetString(TEXT("DCC.CrashReport"), TEXT("Webhook"), Webhook, GGameIni);
		Webhook.TrimStartAndEndInline();
		Webhook.TrimQuotesInline();
		// An unquoted URL in an .ini loses everything after "//" (it reads as a comment), which left "https:" in the
		// 2026-12-04.2219 build. Fall back to the party's channel when the config value is not a whole address.
		if (!Webhook.StartsWith(TEXT("https://discord.com/api/webhooks/")))
		{
			Webhook = TEXT("https://discord.com/api/webhooks/1578606248646152312/X_LVXXow-0jeiZCGFJLX2q4LUUQmdaE83Srv24pju7ZcOWPko85NN4WcYP98nmdN_FMq");
		}
		if (!GPending || GSending)
		{
			return;
		}

		// The message: who, which build, the error. Discord caps a message at 2000 characters.
		const FString Crawler = DCCSession::GetPreferredCrawler().ToString();
		FString Content = FString::Printf(TEXT("**Crash** from **%s** on build `%s`\n```\n%s```"),
			Crawler.IsEmpty() ? TEXT("someone") : *Crawler, *DCCBuildStamp::Get(), *GErrorBlock.Left(1700));
		TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetStringField(TEXT("username"), TEXT("DCD Crash Reports"));
		Json->SetStringField(TEXT("content"), Content.Left(1990));
		FString Payload;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Payload);
		FJsonSerializer::Serialize(Json, Writer);

		const FString Boundary = TEXT("----DCCCrash") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		TArray<uint8> Body;
		AppendUtf8(Body, FString::Printf(TEXT("--%s\r\nContent-Disposition: form-data; name=\"payload_json\"\r\nContent-Type: application/json\r\n\r\n%s\r\n"), *Boundary, *Payload));

		// The log's last 1.5 MB (the crash is at the end), and the dump if it fits under Discord's 10 MB.
		int32 Index = 0;
		TArray<uint8> LogBytes;
		if (FFileHelper::LoadFileToArray(LogBytes, *GLogPath))
		{
			constexpr int32 MaxLog = 1536 * 1024;
			if (LogBytes.Num() > MaxLog)
			{
				LogBytes.RemoveAt(0, LogBytes.Num() - MaxLog);
			}
			AppendFile(Body, Boundary, Index++, FString::Printf(TEXT("%s-%s.log"), *Crawler, *DCCBuildStamp::Get()), LogBytes);
		}
		TArray<uint8> DumpBytes;
		if (!GDumpPath.IsEmpty() && IFileManager::Get().FileSize(*GDumpPath) < 8 * 1024 * 1024 && FFileHelper::LoadFileToArray(DumpBytes, *GDumpPath))
		{
			AppendFile(Body, Boundary, Index++, TEXT("UEMinidump.dmp"), DumpBytes);
		}
		AppendUtf8(Body, FString::Printf(TEXT("--%s--\r\n"), *Boundary));

		TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
		Request->SetURL(Webhook);
		Request->SetVerb(TEXT("POST"));
		Request->SetHeader(TEXT("Content-Type"), TEXT("multipart/form-data; boundary=") + Boundary);
		Request->SetContent(MoveTemp(Body));
		Request->OnProcessRequestComplete().BindLambda([Done](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
		{
			GSending = false;
			const int32 Code = Response.IsValid() ? Response->GetResponseCode() : 0;
			const bool bOk = bConnected && Code >= 200 && Code < 300;
			UE_LOG(LogTemp, Log, TEXT("[DCC Crash] Report sent: %s (HTTP %d)"), bOk ? TEXT("ok") : TEXT("failed"), Code);
			if (bOk)
			{
				GPending = false;
			}
			if (Done)
			{
				Done(bOk, bOk ? TEXT("Crash report sent. Thank you!") : FString::Printf(TEXT("Could not send the crash report (%d). Try again in a minute."), Code));
			}
		});
		GSending = true;
		Request->ProcessRequest();
	}
}
