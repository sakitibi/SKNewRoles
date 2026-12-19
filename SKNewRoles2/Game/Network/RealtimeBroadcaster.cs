using Godot;
using System.Collections.Generic;
using System.Threading.Tasks;
using SKNewRoles2.SessionManagerSystem;
using System.Buffers.Text;
using System;
using System.Text;

namespace SKNewRoles2.Game.Network
{
    public static class RealtimeBroadcaster
    {
        private static Node GetBroadcasterNode()
        {
            if (Engine.GetMainLoop() is SceneTree tree)
            {
                Node node = tree.CurrentScene?.GetNode<Node>("RealtimeBroadcaster");
                if (node == null)
                {
                    GD.PrintErr("❌ [RealtimeBroadcaster] シーンツリー上に 'RealtimeBroadcaster' ノードが見つかりません。");
                }
                return node;
            }
            return null;
        }

        private static string GetTopicName()
        {
            string topic = RealtimeTopicProvider.GetCurrentTopic();
            if (string.IsNullOrEmpty(topic))
            {
                GD.PrintErr("⚠️ [RealtimeBroadcaster] トピック名が空です。デフォルトのトピックを使用します。");
                return "realtime:public:lobbies";
            }
            return topic;
        }

        /// <fsummary>
        /// チャンネルへの参加が完了するまで最大数回リトライして待機する共通ヘルパー
        /// </fsummary>
        private static async Task<bool> EnsureJoinedAsync(RealtimeConnection connection, string actionName)
        {
            if (connection == null)
            {
                GD.PrintErr($"❌ [RealtimeBroadcaster] {actionName} 失敗: connection が null です。");
                return false;
            }

            for (int i = 0; i < 5; i++)
            {
                if (connection.IsJoinedChannel) return true;
                
                if (i == 0)
                {
                    GD.Print($"⏳ [RealtimeBroadcaster] {actionName} チャンネル未参加のため待機中...");
                }
                await Task.Delay(200);
            }

            if (!connection.IsJoinedChannel)
            {
                GD.PrintErr($"❌ [RealtimeBroadcaster] {actionName} 失敗: チャンネル参加タイムアウト（未参加状態）。");
                return false;
            }
            return true;
        }

        public async static Task SendTransformAsync(RealtimeConnection connection, float px, float py, float pz, float rx, float ry, float rz)
        {
            if (!await EnsureJoinedAsync(connection, "SendTransformAsync")) return;

            string topic = GetTopicName();
            string senderId = SessionManager.Instance?.CurrentSession?.User?.Id ?? $"Guest_{SessionManager.Instance?.CurrentRoomCode}";

            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_transform", connection.CppObject, topic, senderId, px, py, pz, rx, ry, rz);
        }

        public async static Task SendRoleAsync(RealtimeConnection connection, string targetPlayerId, uint role, uint faction)
        {
            if (!await EnsureJoinedAsync(connection, "SendRoleAsync")) return;

            string topic = GetTopicName();
            GD.Print($"📡 [RealtimeBroadcaster] 役職データ送信試行: Topic={topic}, Target={targetPlayerId}, Role={role}, Faction={faction}");
            
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_role", connection.CppObject, topic, targetPlayerId, role, faction);
            GD.Print($"✅ [RealtimeBroadcaster] 役職データの送信メソッドを呼び出しました (Target={targetPlayerId})");
        }

        public async static Task SendHpAsync(RealtimeConnection connection, string playerId, uint currentHp, uint maxHp)
        {
            if (!await EnsureJoinedAsync(connection, "SendHpAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_hp", connection.CppObject, topic, playerId, currentHp, maxHp);
            GD.Print($"❤️ [RealtimeBroadcaster] HP送信: Player={playerId}, HP={currentHp}/{maxHp}");
        }

        public async static Task SendHungerAsync(RealtimeConnection connection, string playerId, uint currentHunger, uint maxHunger)
        {
            if (!await EnsureJoinedAsync(connection, "SendHungerAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_hunger", connection.CppObject, topic, playerId, currentHunger, maxHunger);
            GD.Print($"🍖 [RealtimeBroadcaster] 空腹度送信: Player={playerId}, Hunger={currentHunger}/{maxHunger}");
        }

        public async static Task SendHotbarSlotAsync(RealtimeConnection connection, string playerId, int slotIndex)
        {
            if (!await EnsureJoinedAsync(connection, "SendHotbarSlotAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_hotbar_slot", connection.CppObject, topic, playerId, slotIndex);
            GD.Print($"slot [RealtimeBroadcaster] ホットバースロット送信: Player={playerId}, Slot={slotIndex}");
        }

        public static async Task SendHotbarItemAsync(RealtimeConnection connection, string playerId, int slotIndex, string itemId, ushort count)
        {
            if (!await EnsureJoinedAsync(connection, "SendHotbarItemAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_hotbar_item", connection.CppObject, topic, playerId, slotIndex, itemId, count);
            GD.Print($"📦 [RealtimeBroadcaster] ホットバーアイテム送信: Player={playerId}, Slot={slotIndex}, Item={itemId}, Count={count}");
        }

        public static async Task SendAttackAsync(RealtimeConnection connection, string attackerId, string targetId, uint damage)
        {
            if (!await EnsureJoinedAsync(connection, "SendAttackAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_attack", connection.CppObject, topic, attackerId, targetId, damage);
            GD.Print($"⚔️ [RealtimeBroadcaster] 攻撃送信: Attacker={attackerId} -> Target={targetId}, Damage={damage}");
        }

        public static async Task SendSkinAsync(RealtimeConnection connection, string playerId, Dictionary<string, string> skinPresets)
        {
            if (!await EnsureJoinedAsync(connection, "SendSkinAsync")) return;

            string topic = GetTopicName();
            Godot.Collections.Dictionary<string, string> godotDict = new(skinPresets);
            
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_skin", connection.CppObject, topic, playerId, godotDict);
            GD.Print($"👕 [RealtimeBroadcaster] スキン送信: Player={playerId}");
        }

        public async static Task SendLeaveAsync(RealtimeConnection connection, string playerId)
        {
            if (!await EnsureJoinedAsync(connection, "SendLeaveAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_player_leave", connection.CppObject, topic, playerId);
            GD.Print($"🚪 [RealtimeBroadcaster] 退出送信: Player={playerId}");
        }

        public static async Task SendGameOverAsync(RealtimeConnection connection, uint winningFaction)
        {
            if (!await EnsureJoinedAsync(connection, "SendGameOverAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_game_over", connection.CppObject, topic, winningFaction);
            GD.Print($"🏁 [RealtimeBroadcaster] ゲームオーバー送信: Faction={winningFaction}");
        }

        public async static Task SendInitCompleteAsync(RealtimeConnection connection, string playerId)
        {
            if (!await EnsureJoinedAsync(connection, "SendInitCompleteAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            node.Call("send_init_complete", connection.CppObject, topic, playerId);
            GD.Print($"✅ [RealtimeBroadcaster] 初期化完了送信: Player={playerId}");
        }

        public static async Task SendChatMessageAsync(
            RealtimeConnection connection,
            string senderId,
            string senderName,
            string message,
            string channel = "all"
        )
        {
            if (string.IsNullOrWhiteSpace(message)) return;
            if (!await EnsureJoinedAsync(connection, "SendChatMessageAsync")) return;

            string topic = GetTopicName();
            Node node = GetBroadcasterNode();
            if (node == null) return;

            string b64SenderName = Convert.ToBase64String(Encoding.UTF8.GetBytes(senderName));
            string b64Message = Convert.ToBase64String(Encoding.UTF8.GetBytes(message));

            node.Call("send_chat_message", connection.CppObject, topic, senderId, b64SenderName, b64Message, channel);
            GD.Print($"💬 [RealtimeBroadcaster] チャット送信: [{channel}] {senderName}: {message}");
        }
    }
}