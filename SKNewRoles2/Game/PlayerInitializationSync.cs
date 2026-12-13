using System.Collections.Generic;
using System.Threading.Tasks;
using Godot;
using SKNewRoles2.Game.Network;

namespace SKNewRoles2.Game
{
    public static class PlayerInitializationSync
    {
        public static async Task WaitForAllPlayersInitializedAsync(
            MainGameScene scene,
            RealtimeConnection connection,
            string myUserId,
            bool isHost,
            int timeoutMs = 30000
        )
        {
            if (connection == null) return;

            HashSet<string> readyIds = [];
            if (!string.IsNullOrEmpty(myUserId))
            {
                readyIds.Add(myUserId);
            }

            HashSet<string> expectedIds = CollectExpectedPlayerIds(scene, myUserId);

            void HandleInitComplete(string completedUserId)
            {
                if (!string.IsNullOrEmpty(completedUserId))
                {
                    readyIds.Add(completedUserId);
                    GD.Print($"✅ [PlayerInitializationSync] 初期化完了通知を受信: {completedUserId} (完了済み: {readyIds.Count}/{expectedIds.Count}人)");
                }
            }

            void HandlePlayerLeave(string leftPlayerId)
            {
                if (!string.IsNullOrEmpty(leftPlayerId) && leftPlayerId != myUserId)
                {
                    expectedIds.Remove(leftPlayerId);
                    GD.Print($"🚪 [PlayerInitializationSync] 待機中にプレイヤーが退出したため期待リストから除外: {leftPlayerId}");
                }
            }

            connection.OnPlayerInitCompleteReceived += HandleInitComplete;
            connection.OnPlayerLeaveReceived += HandlePlayerLeave;

            try
            {
                await RealtimeBroadcaster.SendInitCompleteAsync(connection, myUserId);

                if (!isHost)
                {
                    return;
                }

                int elapsedMs = 0;
                const int pollIntervalMs = 100;

                while (elapsedMs < timeoutMs)
                {
                    connection.Poll();

                    if (expectedIds.Count > 0 && expectedIds.IsSubsetOf(readyIds))
                    {
                        GD.Print($"🎉 [PlayerInitializationSync] 参加メンバー全員（{expectedIds.Count}人）の初期化完了を確認しました！");
                        return;
                    }

                    await Task.Delay(pollIntervalMs);
                    elapsedMs += pollIntervalMs;
                }

                GD.PrintErr($"⚠️ [PlayerInitializationSync] 初期化完了待機のタイムアウト（{timeoutMs}ms）。完了={readyIds.Count} / 期待={expectedIds.Count}");
            }
            finally
            {
                connection.OnPlayerInitCompleteReceived -= HandleInitComplete;
                connection.OnPlayerLeaveReceived -= HandlePlayerLeave;
            }
        }

        private static HashSet<string> CollectExpectedPlayerIds(MainGameScene scene, string myUserId)
        {
            HashSet<string> expected = [];
            if (!string.IsNullOrEmpty(myUserId))
            {
                expected.Add(myUserId);
            }

            if (scene?.Usernames != null)
            {
                foreach (KeyValuePair<string, string> kvp in scene.Usernames)
                {
                    if (!string.IsNullOrEmpty(kvp.Key))
                    {
                        expected.Add(kvp.Key);
                    }
                }
            }

            Node2D lobbyManagerNode = scene?.GetNodeOrNull<Node2D>("LobbyManager");
            if (lobbyManagerNode != null && lobbyManagerNode.HasMethod("get_remote_player_usernames"))
            {
                Godot.Collections.Dictionary usernamesDict = lobbyManagerNode.Call("get_remote_player_usernames").AsGodotDictionary();
                foreach (KeyValuePair<Variant, Variant> kvp in usernamesDict)
                {
                    string playerId = kvp.Key.ToString();
                    if (!string.IsNullOrEmpty(playerId))
                    {
                        expected.Add(playerId);
                    }
                }
            }

            return expected;
        }
    }
}