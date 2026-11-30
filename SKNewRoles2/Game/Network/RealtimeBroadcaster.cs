using Godot;
using System.Collections.Generic;
using System.Threading.Tasks;
using SKNewRoles2.SessionManagerSystem;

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

        public static Task SendTransformAsync(RealtimeConnection connection, float px, float py, float pz, float rx, float ry, float rz)
        {
            if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

            string topic = GetTopicName();
            string senderId = SessionManager.Instance?.CurrentSession?.User?.Id ?? $"Guest_{SessionManager.Instance?.CurrentRoomCode}";

            Node node = GetBroadcasterNode();
            node?.Call("send_transform", connection.CppObject, topic, senderId, px, py, pz, rx, ry, rz);

            return Task.CompletedTask;
        }

        public static Task SendRoleAsync(RealtimeConnection connection, string targetPlayerId, uint role, uint faction)
        {
            if (connection == null)
            {
                GD.PrintErr("❌ [RealtimeBroadcaster] SendRoleAsync 失敗: connection が null です。");
                return Task.CompletedTask;
            }
            if (!connection.IsJoinedChannel)
            {
                GD.PrintErr($"❌ [RealtimeBroadcaster] SendRoleAsync 失敗: チャンネルに未参加です (Target={targetPlayerId})。");
                return Task.CompletedTask;
            }

            string topic = GetTopicName();
            GD.Print($"📡 [RealtimeBroadcaster] 役職データ送信試行: Topic={topic}, Target={targetPlayerId}, Role={role}, Faction={faction}");
            
            Node node = GetBroadcasterNode();
            if (node == null)
            {
                GD.PrintErr("❌ [RealtimeBroadcaster] SendRoleAsync 失敗: C++側の RealtimeBroadcaster ノードが取得できません。");
                return Task.CompletedTask;
            }

            node.Call("send_role", connection.CppObject, topic, targetPlayerId, role, faction);
            GD.Print($"✅ [RealtimeBroadcaster] 役職データの送信メソッドを呼び出しました (Target={targetPlayerId})");

            return Task.CompletedTask;
        }

        public static Task SendHpAsync(RealtimeConnection connection, string playerId, uint currentHp, uint maxHp)
        {
        	if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

			string topic = GetTopicName();
			Node node = GetBroadcasterNode();
			node?.Call("send_hp", connection.CppObject, topic, playerId, currentHp, maxHp);

			return Task.CompletedTask;
		}

		public static Task SendHungerAsync(RealtimeConnection connection, string playerId, uint currentHunger, uint maxHunger)
		{
			if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

			string topic = GetTopicName();
			Node node = GetBroadcasterNode();
			node?.Call("send_hunger", connection.CppObject, topic, playerId, currentHunger, maxHunger);

			return Task.CompletedTask;
		}

		public static Task SendHotbarSlotAsync(RealtimeConnection connection, string playerId, int slotIndex)
		{
			if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

			string topic = GetTopicName();
			Node node = GetBroadcasterNode();
			node?.Call("send_hotbar_slot", connection.CppObject, topic, playerId, slotIndex);

			return Task.CompletedTask;
		}

		public static Task SendHotbarItemAsync(RealtimeConnection connection, string playerId, int slotIndex, string itemId, ushort count)
		{
			if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

			string topic = GetTopicName();
			Node node = GetBroadcasterNode();
			node?.Call("send_hotbar_item", connection.CppObject, topic, playerId, slotIndex, itemId, count);

			return Task.CompletedTask;
		}

		public static Task SendAttackAsync(RealtimeConnection connection, string attackerId, string targetId, uint damage)
		{
			if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

			string topic = GetTopicName();
			Node node = GetBroadcasterNode();
			node?.Call("send_attack", connection.CppObject, topic, attackerId, targetId, damage);

			return Task.CompletedTask;
		}

		public static async Task SendSkinAsync(RealtimeConnection connection, string playerId, Dictionary<string, string> skinPresets)
		{
			if (connection == null || !connection.IsJoinedChannel) return;

			string topic = GetTopicName();
			Godot.Collections.Dictionary<string, string> godotDict = new(skinPresets);
			
			Node node = GetBroadcasterNode();
			node?.Call("send_skin", connection.CppObject, topic, playerId, godotDict);

			await Task.CompletedTask;
		}

		public static Task SendLeaveAsync(RealtimeConnection connection, string playerId)
		{
			if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

			string topic = GetTopicName();
			Node node = GetBroadcasterNode();
			node?.Call("send_player_leave", connection.CppObject, topic, playerId);

			return Task.CompletedTask;
		}

		public static Task SendGameOverAsync(RealtimeConnection connection, uint winningFaction)
		{
			if (connection == null || !connection.IsJoinedChannel) return Task.CompletedTask;

			string topic = GetTopicName();
			Node node = GetBroadcasterNode();
			node?.Call("send_game_over", connection.CppObject, topic, winningFaction);

			return Task.CompletedTask;
		}
	}
}