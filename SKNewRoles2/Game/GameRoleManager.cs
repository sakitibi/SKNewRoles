using Godot;
using Godot.Collections;
using System;
using System.Threading.Tasks;
using SKNewRoles2.Game.Network;
using SKNewRoles2.SessionManagerSystem;
using System.Collections.Generic;

namespace SKNewRoles2.Game
{
    public partial class GameRoleManager(MainGameScene scene) : Node
    {
        private Node _roleManagerCpp;
        private RealtimeConnection _connection;
        private Dictionary assignmentResult;

        public uint MyRole { get; private set; } = 0;
        public uint MyFaction { get; private set; } = 0;
        public bool HasRoleReceived { get; private set; } = false;
        public Dictionary RoleCountsDict { get; set; } = [];
        public Dictionary RoleFactionsDict { get; set; } = [];

        public event Action<uint, uint> OnRoleApplied;

        public void Initialize(Node roleManagerCppNode, RealtimeConnection connection)
        {
            _roleManagerCpp = roleManagerCppNode;
            _connection = connection;

            if (_connection != null)
            {
                _connection.OnRoleAssignedReceived += OnRoleAssignedReceived;
                GD.Print("✅ [GameRoleManager] RealtimeConnection の OnRoleAssignedReceived イベントを購読しました。");
            }
            else
            {
                GD.PrintErr("❌ [GameRoleManager] Initialize 時に connection が null です。");
            }
        }

        public async Task AssignRolesToAllPlayers(string myUserId)
        {
            GD.Print($"🎲 [AssignRoles] 役職割り当て処理を開始します。自ID: {myUserId}");

            if (_roleManagerCpp == null || !_roleManagerCpp.HasMethod("assign_roles"))
            {
                GD.PrintErr("❌ [AssignRoles] RoleManager C++ ノードが正しく設定されていないか、'assign_roles' メソッドが存在しません。");
                return;
            }

            Godot.Collections.Array playerIdsArray = [];
            List<string> roomPlayers = SessionManager.Instance?.CurrentRoomPlayerIds;
            
            byte roomPlayersCount = (byte)(roomPlayers?.Count ?? 0);

            if (roomPlayers != null && roomPlayersCount > 0)
            {
                for (byte i = 0; i < roomPlayersCount; i++)
                {
                    playerIdsArray.Add(roomPlayers[i]);
                    GD.Print($"📋 [AssignRoles] ルーム参加者IDを追加 [{i}]: {roomPlayers[i]}");
                }
            }
            else
            {
                playerIdsArray.Add(myUserId);
                GD.Print($"⚠️ [AssignRoles] ルーム参加者リストが取得できないため、自IDのみを追加します: {myUserId}");
            }

            uint witchRoleId = RoleInfo.GetRoleId("witch");

            RoleCountsDict ??= [];
            RoleFactionsDict ??= [];

            RoleCountsDict[witchRoleId] = 1;
            RoleFactionsDict[witchRoleId] = 1;

            GD.Print($"🎲 [AssignRoles] 合計 {playerIdsArray.Count} 人のプレイヤーへ役職を割り当てます (Witch ID: {witchRoleId})");

            Variant rawResult = _roleManagerCpp.Call(
                "assign_roles",
                playerIdsArray,
                RoleCountsDict,
                RoleFactionsDict
            );
            assignmentResult = rawResult.AsGodotDictionary();

            if (assignmentResult == null || assignmentResult.Count == 0)
            {
                GD.PrintErr("❌ [AssignRoles] C++ 側からの役職割り当て結果（assignmentResult）が空です。");
                return;
            }

            Godot.Collections.Array keysArray = [..assignmentResult.Keys];
            int count = keysArray.Count;
            GD.Print($"📦 [AssignRoles] C++ から {count} 人分の割り当て結果を受信しました。各プレイヤーへの適用・送信を開始します。");

            for (int i = 0; i < count; i++)
            {
                Variant key = keysArray[i];
                string targetUserId = key.AsString();
                Dictionary roleData = assignmentResult[key].AsGodotDictionary();

                uint assignedRole = roleData["role"].AsUInt32();
                uint assignedFaction = roleData["faction"].AsUInt32();

                GD.Print($"👉 [AssignRoles Loop] TargetUser={targetUserId}, AssignedRole={assignedRole}, AssignedFaction={assignedFaction}");

                Node victoryManager = scene.GetNode<Node>("VictoryManager");
                if (victoryManager != null)
                {
                    victoryManager?.Call("update_player_status", targetUserId, assignedRole, assignedFaction, true);
                    
                    if (targetUserId == myUserId)
                    {
                        victoryManager?.Call("start_game");
                    }
                }

                if (targetUserId != myUserId)
                {
                    if (_connection != null)
                    {
                        GD.Print($"🌐 [AssignRoles] ゲスト (Target={targetUserId}) へネットワーク経由で役職を送信します。");
                        _ = SendRoleWithRetryAsync(targetUserId, assignedRole, assignedFaction);
                    }
                    else
                    {
                        GD.PrintErr($"❌ [AssignRoles] Error: _connection が null のため、ゲスト ({targetUserId}) へ役職を送信できません。");
                    }
                }
                else
                {
                    ApplyRole(assignedRole, assignedFaction);
                }
            }
        }

        private async Task SendRoleWithRetryAsync(string targetUserId, uint role, uint faction)
        {
            for (byte retry = 0; retry < 10; retry++)
            {
                if (_connection == null || !_connection.IsJoinedChannel)
                {
                    GD.Print($"⏳ [SendRoleWithRetry] チャンネル未参加のため再接続を試行中... (試行 {retry + 1}/10) [Target={targetUserId}]");
                    
                    if (_connection != null)
                    {
                        await _connection.EnsureConnectedAsync();
                    }

                    await Task.Delay(1000);
                    continue;
                }

                try
                {
                    GD.Print($"📡 [SendRoleWithRetry] ゲスト (Target={targetUserId}) へ役職データを送信中 (試行 {retry + 1}/10)... Role={role}, Faction={faction}");
                    await RealtimeBroadcaster.SendRoleAsync(_connection, targetUserId, role, faction);
                    return;
                }
                catch (Exception ex)
                {
                    GD.PrintErr($"⚠️ [SendRoleWithRetry] 送信失敗 ({ex.Message})。再接続してリトライします (試行 {retry + 1}/10)");
                    
                    if (_connection != null)
                    {
                        await _connection.EnsureConnectedAsync();
                    }

                    await Task.Delay(1000);
                }
            }
            
            GD.PrintErr($"❌ [SendRoleWithRetry] タイムアウト: 接続およびチャンネル参加に失敗し、ゲスト ({targetUserId}) への役職送信ができませんでした。");
        }
        public async Task<bool> WaitForRoleAssignedAsync(int timeoutMs = 15000, int checkIntervalMs = 200)
        {
            int maxLoop = timeoutMs / checkIntervalMs;
            uint loopCheck = 0;

            GD.Print($"⏳ [WaitForRoleAssignedAsync] 役職データの受信待ちを開始します (最大 {timeoutMs}ms)...");

            while (!HasRoleReceived && loopCheck < maxLoop)
            {
                _connection?.Poll();

                if (loopCheck % 10 == 0)
                {
                    GD.Print($"⏳ [WaitForRoleAssignedAsync] 待機中... ({loopCheck * checkIntervalMs}ms / {timeoutMs}ms, HasRoleReceived={HasRoleReceived})");
                }

                await Task.Delay(checkIntervalMs);
                loopCheck++;
            }

            if (HasRoleReceived)
            {
                GD.Print("✅ [WaitForRoleAssignedAsync] 役職データの受信を確認しました。");
            }
            else
            {
                GD.PrintErr($"⚠️ [WaitForRoleAssignedAsync] タイムアウト ({timeoutMs}ms) しました。役職データが届きませんでした。現在の自ID: {GetMyUserId()}");
            }

            return HasRoleReceived;
        }

        private void OnRoleAssignedReceived(string targetUserId, uint roleId, uint factionId)
        {
            string myUserId = GetMyUserId();
            GD.Print($"📩 [OnRoleAssignedReceived] 受信イベント検知: TargetUser='{targetUserId}', 自分のID='{myUserId}', Role={roleId}, Faction={factionId}");

            if (targetUserId != myUserId && !string.IsNullOrEmpty(targetUserId))
            {
                GD.Print($"ℹ️ [OnRoleAssignedReceived] 自分宛てではないためスキップします (Target: '{targetUserId}' != Me: '{myUserId}')");
                return;
            }

            if (HasRoleReceived)
            {
                GD.Print($"ℹ️ [OnRoleAssignedReceived] すでに役職が適用済みのためスキップします (CurrentRole={MyRole}, CurrentFaction={MyFaction})");
                return;
            }

            ApplyRole(roleId, factionId);
            GD.Print($"✨ [OnRoleAssignedReceived] 役職データの受信・適用が成功しました: Role={MyRole}, Faction={MyFaction}");
        }

        public void ApplyRole(uint roleId, uint factionId)
        {
            MyRole = roleId;
            MyFaction = factionId;
            HasRoleReceived = true;
            GD.Print($"✨ [ApplyRole] 自分の役職が正常に適用されました: Role={MyRole}, Faction={MyFaction}");

            OnRoleApplied?.Invoke(MyRole, MyFaction);
        }

        private static string GetMyUserId()
        {
            string myUserId = SessionManager.Instance?.CurrentSession?.User?.Id;
            if (string.IsNullOrEmpty(myUserId))
            {
                myUserId = $"Guest_{SessionManager.Instance?.CurrentRoomCode ?? "SingleTest"}";
            }
            return myUserId;
        }

        public override void _ExitTree()
        {
            if (_connection != null)
            {
                _connection.OnRoleAssignedReceived -= OnRoleAssignedReceived;
                GD.Print("🔌 [GameRoleManager] OnRoleAssignedReceived イベントの購読を解除しました。");
            }
        }
    }
}