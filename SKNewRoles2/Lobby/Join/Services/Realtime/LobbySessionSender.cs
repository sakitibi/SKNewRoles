using Godot;
using System.Collections.Generic;
using System.Text.Json;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;

namespace SKNewRoles2.Lobby.JOIN.Services.Realtime
{
    public static class LobbySessionSender
    {
        /// <summary>
        /// ホストから全員に向けてゲーム開始シグナルを送信します。
        /// </summary>
        public static void SendStartGame()
        {
            WebSocketPeer client = RealtimeConnectionService.RealtimeClient;
            if (!LobbyBroadcastClient.IsOpen(client))
            {
                GD.PrintErr($"❌ [ゲーム開始送信失敗] WebSocketがオープン状態ではありません！ ReadyState: {client?.GetReadyState()}");
                return;
            }

            string json = LobbyBroadcastClient.SerializeBroadcast(
                eventName: "start_game",
                innerPayload: new { }
            );

            Error err = LobbyBroadcastClient.SendJson(client, json);
            if (err == Error.Ok)
            {
                GD.Print($"📡 [ゲーム開始送信成功] JSONを送信しました -> Topic: {LobbyBroadcastClient.GetTopic()} | JSON: {json}");
            }
            else
            {
                GD.PrintErr($"❌ [ゲーム開始送信エラー] SendText Failed with Error: {err}");
            }
        }

        /// <summary>
        /// 部屋からの退出を他のプレイヤーに通知します。
        /// </summary>
        public static void SendLeave()
        {
            WebSocketPeer client = RealtimeConnectionService.RealtimeClient;
            if (!LobbyBroadcastClient.IsOpen(client))
            {
                GD.PrintErr($"⚠️ [退出通知スキップ] WebSocketがオープンではありません。ReadyState: {client?.GetReadyState()}");
                return;
            }

            string senderId = LobbyBroadcastClient.GetSenderId();
            string json = LobbyBroadcastClient.SerializeBroadcast(
                eventName: "player_leave",
                innerPayload: new
                {
                    player_id = senderId
                }
            );

            Error err = LobbyBroadcastClient.SendJson(client, json);
            if (err == Error.Ok)
            {
                GD.Print($"📡 [退出通知送信] 退出ブロードキャストを送信しました -> Topic: {LobbyBroadcastClient.GetTopic()} | PlayerID: {senderId}");
            }
            else
            {
                GD.PrintErr($"❌ [退出通知送信エラー] Error: {err}");
            }
        }

        /// <summary>
        /// 役職アサイン設定を他のプレイヤーに通知します。
        /// </summary>
        public static void SendRoleAssign(Dictionary<uint, ushort> roleAssignSetting)
        {
            WebSocketPeer client = RealtimeConnectionService.RealtimeClient;
            if (!LobbyBroadcastClient.IsOpen(client))
            {
                GD.PrintErr($"⚠️ [役職設定通知スキップ] WebSocketがオープンではありません。ReadyState: {client?.GetReadyState()}");
                return;
            }

            if (SessionManager.Instance?.IsHost != true)
            {
                return;
            }

            string senderId = LobbyBroadcastClient.GetSenderId();
            string json = LobbyBroadcastClient.SerializeBroadcast(
                eventName: "role_assign_setting",
                innerPayload: new
                {
                    player_id = senderId,
                    role_assign = JsonSerializer.Serialize(roleAssignSetting)
                }
            );

            Error err = LobbyBroadcastClient.SendJson(client, json);
            if (err == Error.Ok)
            {
                GD.Print($"📡 [役職設定通知送信] 役職設定ブロードキャストを送信しました -> Topic: {LobbyBroadcastClient.GetTopic()} | PlayerID: {senderId}");
            }
            else
            {
                GD.PrintErr($"❌ [役職設定通知送信エラー] Error: {err}");
            }
        }
    }
}