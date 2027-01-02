using Godot;
using System.Threading.Tasks;

namespace SKNewRoles2.Lobby.JOIN.Services.Realtime
{
    public static class LobbyTransformSender
    {
        /// <summary>
        /// 自分の最新の3D座標を送信します。
        /// </summary>
        public static async Task SendTransformBroadcastAll(float px, float py, float pz, float rx, float ry, float rz)
        {
            string userId = LobbyBroadcastClient.GetCurrentUserIdOrDefault();
            GD.Print($"LobbySendTransformBroadcastAll を実行 user_id: {userId}");

            WebSocketPeer client = await LobbyBroadcastClient.WaitForOpenClientAsync(maxRetries: 10, delayMs: 500);
            if (client == null)
            {
                return;
            }

            string senderId = LobbyBroadcastClient.GetSenderId();
            string json = LobbyBroadcastClient.SerializeBroadcast(
                eventName: "transform_all",
                innerPayload: new
                {
                    player_id = senderId,
                    px, py, pz,
                    rx, ry, rz
                }
            );

            Error err = LobbyBroadcastClient.SendJson(client, json);
            if (err != Error.Ok)
            {
                GD.PrintErr($"❌ [LobbySendTransform 失敗] Error Code: {err} | Topic: {LobbyBroadcastClient.GetTopic()}");
            }
        }
    }
}