using Godot;
using System.Collections.Generic;
using System.Threading.Tasks;

namespace SKNewRoles2.Lobby.JOIN.Services.Realtime
{
    public static class LobbyProfileSender
    {
        /// <summary>
        /// 自分のスキン設定を全員に送信します。
        /// </summary>
        public static async Task SendSkinBroadcast(Dictionary<string, string> skinPresets)
        {
            string userId = LobbyBroadcastClient.GetCurrentUserIdOrDefault();
            GD.Print($"[RealtimeLobbySender] LobbySendSkinBroadcast called for user_id: {userId}");

            WebSocketPeer client = await LobbyBroadcastClient.WaitForOpenClientAsync(maxRetries: 20, delayMs: 500);
            if (client == null)
            {
                WebSocketPeer currentClient = RealtimeConnectionService.RealtimeClient;
                GD.PrintErr($"⚠️ [スキン送信スキップ] WebSocketがオープンではありません。ReadyState: {currentClient?.GetReadyState()}");
                return;
            }

            string senderId = LobbyBroadcastClient.GetSenderId();
            string json = LobbyBroadcastClient.SerializeBroadcast(
                eventName: "player_skin",
                innerPayload: new
                {
                    player_id = senderId,
                    skins = skinPresets
                }
            );

            for (byte i = 0; i < 3; i++)
            {
                if (!LobbyBroadcastClient.IsOpen(client))
                {
                    break;
                }

                Error err = LobbyBroadcastClient.SendJson(client, json);
                if (err == Error.Ok)
                {
                    GD.Print($"📡 [スキン送信] スキン情報をブロードキャストしました (Attempt {i + 1}/3) -> PlayerID: {senderId}");
                }
                else
                {
                    GD.PrintErr($"❌ [スキン送信エラー] Error: {err} (Attempt {i + 1}/3)");
                }

                if (i < 2)
                {
                    await Task.Delay(1000);
                }
            }
        }

        /// <summary>
        /// 自分のユーザー名を全員に送信します。
        /// </summary>
        public static async Task SendUsernameBroadcast(string username)
        {
            WebSocketPeer client = RealtimeConnectionService.RealtimeClient;
            if (!LobbyBroadcastClient.IsOpen(client))
            {
                return;
            }

            string senderId = LobbyBroadcastClient.GetSenderId();
            string json = LobbyBroadcastClient.SerializeBroadcast(
                eventName: "player_username",
                innerPayload: new
                {
                    player_id = senderId,
                    username
                }
            );

            LobbyBroadcastClient.SendJson(client, json);
            GD.Print($"📡 [ユーザー名送信] ユーザー名をブロードキャストしました -> ID: {senderId}, Name: {username}");
            await Task.CompletedTask;
        }
    }
}