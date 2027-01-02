using Godot;
using System.Text.Json;
using System.Threading.Tasks;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;

namespace SKNewRoles2.Lobby.JOIN.Services.Realtime
{
    internal static class LobbyBroadcastClient
    {
        public static string GetTopic() => RealtimeTopicProvider.GetCurrentTopic();

        public static string GetCurrentUserIdOrDefault(string fallback = "Unknown")
        {
            string userId = SessionManager.Instance?.CurrentSession?.User?.Id;
            return string.IsNullOrEmpty(userId) ? fallback : userId;
        }

        public static string GetSenderId()
        {
            string senderId = SessionManager.Instance?.CurrentSession?.User?.Id;
            if (string.IsNullOrEmpty(senderId))
            {
                senderId = $"Guest_{SessionManager.Instance?.CurrentRoomCode}";
            }
            return senderId;
        }

        public static bool IsOpen(WebSocketPeer client)
        {
            return client != null && client.GetReadyState() == WebSocketPeer.State.Open;
        }

        public static async Task<WebSocketPeer> WaitForOpenClientAsync(int maxRetries, int delayMs)
        {
            int retryCount = 0;
            WebSocketPeer client = RealtimeConnectionService.RealtimeClient;

            while (!IsOpen(client) && retryCount < maxRetries)
            {
                await Task.Delay(delayMs);
                client = RealtimeConnectionService.RealtimeClient;
                retryCount++;
            }

            return IsOpen(client) ? client : null;
        }

        public static string SerializeBroadcast(string eventName, object innerPayload)
        {
            RealtimePayload broadcastPayload = new()
            {
                topic = GetTopic(),
                @event = "broadcast",
                payload = new
                {
                    type = "broadcast",
                    @event = eventName,
                    payload = innerPayload
                },
                @ref = null
            };

            return JsonSerializer.Serialize(broadcastPayload);
        }

        public static Error SendJson(WebSocketPeer client, string json)
        {
            return client.SendText(json);
        }
    }
}