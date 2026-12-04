"""Give every rival body under /Game/DCC/Characters/Rivals the four gear sockets (2026-11-29).

Sockets belong to a MESH, not to the skeleton (see CLAUDE.md), so a freshly imported body holds gear at its root until it
has hand_rSocket, hand_lSocket, headSocket and spine_03Socket. They are copied from CJ's mesh (same skeleton, same bone
names). Bodies differ in size, so the fine fit is the Pose Bench's job (Content/DCC/Bench/DCCBench.json), as for every
other body.

Run as a commandlet, editor CLOSED, with an absolute script path:
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<abs path>/Tools/add_rival_sockets.py -unattended -nosplash -nullrhi
"""
import unreal

W = unreal.log_warning
SOURCE = "/Game/DCC/Characters/HockeyWings/SK_HockeyWings"
WANTED = ["hand_rSocket", "hand_lSocket", "headSocket", "spine_03Socket"]

src = unreal.load_asset(SOURCE)
lib = unreal.EditorAssetLibrary
done = 0
for path in lib.list_assets("/Game/DCC/Characters/Rivals", recursive=True, include_folder=False):
    mesh = lib.load_asset(path)
    if not isinstance(mesh, unreal.SkeletalMesh):
        continue
    for name in WANTED:
        if mesh.find_socket(name):
            continue
        model = src.find_socket(name)
        if not model:
            W(f"[rivalsock] source has no {name}")
            continue
        sock = unreal.SkeletalMeshSocket(outer=mesh)
        sock.set_editor_property("socket_name", name)
        sock.set_editor_property("bone_name", model.get_editor_property("bone_name"))
        sock.set_editor_property("relative_location", model.get_editor_property("relative_location"))
        sock.set_editor_property("relative_rotation", model.get_editor_property("relative_rotation"))
        sock.set_editor_property("relative_scale", model.get_editor_property("relative_scale"))
        mesh.add_socket(sock)
    lib.save_loaded_asset(mesh, only_if_is_dirty=False)
    done += 1
    W(f"[rivalsock] {path}: {mesh.num_sockets()} sockets")
W(f"[rivalsock] {done} bodies")
