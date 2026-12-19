using Godot;
using System;
using System.Collections.Generic;
using System.Text;
using System.Text.Json;

namespace SKNewRoles2.Game.Network
{
	public class RealtimeMessageRouter
	{
		public event Action<string, string, uint> OnAttackReceived;
		public event Action<string, float, float, float, float, float, float> OnTransformReceived;
		public event Action<string, int, int> OnHpReceived;
		public event Action<string, int, int> OnHungerReceived;
		public event Action<string, int> OnHotbarSlotReceived;
		public event Action<string, int, string, int> OnHotbarItemReceived;
		public event Action<string, uint, uint> OnRoleAssignedReceived;
		public event Action<string, Dictionary<string, string>> OnSkinReceived;
		public event Action<string> OnPlayerLeaveReceived;
		public event Action<int> OnGameOverReceived;
		public event Action<string> OnPlayerInitCompleteReceived;
		public event Action<string, string, string, string> OnChatMessageReceived;
		public Node VictoryManagerNode { get; set; }

		public void RouteMessage(string message)
		{
			GD.Print($"📥 [WebSocket Raw受信] {message}");

			try
			{
				using JsonDocument doc = JsonDocument.Parse(message);
				JsonElement root = doc.RootElement;

				if (root.TryGetProperty("event", out JsonElement evElem) && evElem.GetString() == "broadcast")
				{
					JsonElement payload = root.GetProperty("payload");
					if (payload.TryGetProperty("type", out JsonElement typeElem))
					{
						string type = typeElem.GetString();

						switch (type)
						{
							case "player_attack":
							{
								string attackerId = payload.GetProperty("attacker_id").GetString();
								string targetId = payload.GetProperty("target_id").GetString();
								uint damage = payload.GetProperty("damage").GetUInt32();
								OnAttackReceived?.Invoke(attackerId, targetId, damage);
								break;
							}
							case "transform_all":
							{
								string playerId = payload.GetProperty("player_id").GetString();
								float px = (float)payload.GetProperty("px").GetDouble();
								float py = (float)payload.GetProperty("py").GetDouble();
								float pz = (float)payload.GetProperty("pz").GetDouble();
								float rx = (float)payload.GetProperty("rx").GetDouble();
								float ry = (float)payload.GetProperty("ry").GetDouble();
								float rz = (float)payload.GetProperty("rz").GetDouble();
								OnTransformReceived?.Invoke(playerId, px, py, pz, rx, ry, rz);
								break;
							}
							case "player_hp":
							{
								string playerId = payload.GetProperty("player_id").GetString();
								int currentHp = payload.GetProperty("current_hp").GetInt32();
								int maxHp = payload.GetProperty("max_hp").GetInt32();
								
								OnHpReceived?.Invoke(playerId, currentHp, maxHp);

								if (currentHp <= 0 && VictoryManagerNode != null)
								{
									GD.Print($"[RealtimeMessageRouter] プレイヤー {playerId} のHPが0以下になったため、死亡処理を呼び出します。");
									VictoryManagerNode.Call("set_player_dead", playerId);
								}
								break;
							}
							case "player_hunger":
							{
								string playerId = payload.GetProperty("player_id").GetString();
								int currentHunger = payload.GetProperty("current_hunger").GetInt32();
								int maxHunger = payload.GetProperty("max_hunger").GetInt32();
								OnHungerReceived?.Invoke(playerId, currentHunger, maxHunger);
								break;
							}
							case "hotbar_slot":
							{
								string playerId = payload.GetProperty("player_id").GetString();
								int slotIndex = payload.GetProperty("slot_index").GetInt32();
								OnHotbarSlotReceived?.Invoke(playerId, slotIndex);
								break;
							}
							case "hotbar_item":
							{
								string playerId = payload.GetProperty("player_id").GetString();
								int slotIndex = payload.GetProperty("slot_index").GetInt32();
								string itemId = payload.GetProperty("item_id").GetString();
								int count = payload.GetProperty("count").GetInt32();
								OnHotbarItemReceived?.Invoke(playerId, slotIndex, itemId, count);
								break;
							}
							case "assign_role":
							{
								string targetPlayerId = payload.GetProperty("target_player_id").GetString();
								uint role = payload.GetProperty("role").GetUInt32();
								uint faction = payload.GetProperty("faction").GetUInt32();
								GD.Print($"🎯 [Router] assign_role イベントを検知しました: Target={targetPlayerId}, Role={role}, Faction={faction}, VictoryManagerNode={(VictoryManagerNode != null ? "OK" : "NULL")}");
								
								if (VictoryManagerNode != null)
								{
									VictoryManagerNode.Call("update_player_status", targetPlayerId, role, faction, true);
									VictoryManagerNode.Call("start_game");
								}

								OnRoleAssignedReceived?.Invoke(targetPlayerId, role, faction);
								break;
							}
							case "player_skin":
							{
								string playerId = payload.GetProperty("player_id").GetString();
								Dictionary<string, string> skinsDict = [];
								if (payload.TryGetProperty("skins", out JsonElement skinsElem))
								{
									foreach (JsonProperty prop in skinsElem.EnumerateObject())
									{
										skinsDict[prop.Name] = prop.Value.GetString();
									}
								}
								OnSkinReceived?.Invoke(playerId, skinsDict);
								break;
							}
							case "player_leave":
							{
								string playerId = payload.GetProperty("player_id").GetString();
								GD.Print($"🚪 [Router] プレイヤー退出イベントを検知しました: PlayerId={playerId}");
								
								if (VictoryManagerNode != null)
								{
									VictoryManagerNode?.Call("remove_player", playerId);
								}

								OnPlayerLeaveReceived?.Invoke(playerId);
								break;
							}
							case "game_over":
							{
								int winningFaction = payload.GetProperty("winning_faction").GetInt32();
								GD.Print($"🏁 [Router] ゲーム終了イベントを検知しました: 勝者陣営 = {winningFaction}");
								OnGameOverReceived?.Invoke(winningFaction);
								break;
							}
							case "init_complete":
							{
								string playerId = null;
								if (payload.TryGetProperty("player_id", out JsonElement pidElem))
								{
									playerId = pidElem.GetString();
								}
								else if (payload.TryGetProperty("sender_id", out JsonElement sidElem))
								{
									playerId = sidElem.GetString();
								}

								if (!string.IsNullOrEmpty(playerId))
								{
									GD.Print($"✅ [Router] init_complete イベントを検知しました: PlayerId={playerId}");
									OnPlayerInitCompleteReceived?.Invoke(playerId);
								}
								else
								{
									GD.PrintErr("⚠️ [Router] init_complete を受信しましたが player_id / sender_id が空でした。");
								}
								break;
							}
							case "chat_message":
							{
								string senderId = payload.TryGetProperty("sender_id", out JsonElement sId) ? sId.GetString() : string.Empty;
								string senderName = payload.TryGetProperty("sender_name", out JsonElement sName) ? sName.GetString() : senderId;
								string text = payload.TryGetProperty("message", out JsonElement msgElem) ? msgElem.GetString() : string.Empty;
								string channel = payload.TryGetProperty("channel", out JsonElement chElem) ? chElem.GetString() : "all";

								string rawSenderName = Encoding.UTF8.GetString(Convert.FromBase64String(senderName));
								string rawText = Encoding.UTF8.GetString(Convert.FromBase64String(text));

								if (!string.IsNullOrWhiteSpace(rawText))
								{
									OnChatMessageReceived?.Invoke(senderId, rawSenderName, rawText, channel);
								}
								break;
							}
						}
					}
				}
			}
			catch (Exception ex)
			{
				GD.PrintErr($"⚠️ [RealtimeMessageRouter] パース例外: {ex.Message}");
			}
		}
	}
}