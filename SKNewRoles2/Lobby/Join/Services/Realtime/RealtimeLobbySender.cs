using System.Collections.Generic;
using System.Threading.Tasks;

namespace SKNewRoles2.Lobby.JOIN.Services.Realtime
{
    public static class RealtimeLobbySender
    {
        public static Task LobbySendTransformBroadcastAll(float px, float py, float pz, float rx, float ry, float rz)
            => LobbyTransformSender.SendTransformBroadcastAll(px, py, pz, rx, ry, rz);

        public static void LobbySendStartGame()
            => LobbySessionSender.SendStartGame();

        public static void LobbySendLeave()
            => LobbySessionSender.SendLeave();

        public static Task LobbySendSkinBroadcast(Dictionary<string, string> skinPresets)
            => LobbyProfileSender.SendSkinBroadcast(skinPresets);

        public static Task LobbySendUsernameBroadcast(string username)
            => LobbyProfileSender.SendUsernameBroadcast(username);

        public static void LobbySendRoleAssign(Dictionary<uint, ushort> roleAssignSetting)
            => LobbySessionSender.SendRoleAssign(roleAssignSetting);
    }
}