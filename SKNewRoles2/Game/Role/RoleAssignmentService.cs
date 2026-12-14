using Godot;
using Godot.Collections;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using SKNewRoles2.Game.Network;
using SKNewRoles2.SessionManagerSystem;

namespace SKNewRoles2.Game.Role
{
    public class RoleAssignmentService(MainGameScene scene, RealtimeConnection connection)
    {
        private readonly RealtimeConnection _connection = connection;

        public async Task AssignRolesAsync(Node roleManagerCpp, string myUserId, GameRoleState roleState)
        {
            GD.Print($"🎲 [AssignRoles] 役職割り当て処理を開始します。自ID: {myUserId}");

            if (roleManagerCpp == null || !roleManagerCpp.HasMethod("assign_roles"))
            {
                GD.PrintErr("❌ [AssignRoles] RoleManager C++ ノードが正しく設定されていないか、メソッドが存在しません。");
                return;
            }

            Godot.Collections.Array playerIdsArray = [];
            List<string> roomPlayers = SessionManager.Instance?.CurrentRoomPlayerIds;

            if (roomPlayers != null && roomPlayers.Count > 0)
            {
                foreach (string playerId in roomPlayers)
                {
                    playerIdsArray.Add(playerId);
                }
            }
            else
            {
                playerIdsArray.Add(myUserId);
            }

            uint witchRoleId = RoleInfo.GetRoleId("witch");
            uint fortuneTellerRoleId = RoleInfo.GetRoleId("fortune_teller");

            roleState.RoleCountsDict[witchRoleId] = 1;
            roleState.RoleCountsDict[fortuneTellerRoleId] = 1;
            roleState.RoleFactionsDict[witchRoleId] = 1;
            roleState.RoleFactionsDict[fortuneTellerRoleId] = 0;

            Variant rawResult = roleManagerCpp.Call(
                "assign_roles",
                playerIdsArray,
                roleState.RoleCountsDict,
                roleState.RoleFactionsDict
            );

            if (rawResult.VariantType != Variant.Type.Dictionary)
            {
                GD.PrintErr($"❌ [AssignRoles] C++ 側からの戻り値が辞書ではありません: Type={rawResult.VariantType}, Raw={rawResult}");
                return;
            }

            Dictionary assignmentResult = rawResult.AsGodotDictionary();
            if (assignmentResult == null || assignmentResult.Count == 0)
            {
                GD.PrintErr("❌ [AssignRoles] C++ 側からの割り当て結果が空です。");
                return;
            }

            List<Task> sendTasks = [];

            foreach (Variant key in assignmentResult.Keys)
            {
                string targetUserId = key.AsString();
                Variant rawEntry = assignmentResult[key];

                if (rawEntry.VariantType != Variant.Type.Dictionary)
                {
                    GD.PrintErr($"❌ [AssignRoles] userId={targetUserId} の値が辞書ではありません: Type={rawEntry.VariantType}, Val={rawEntry}");
                    continue;
                }

                Dictionary roleData = rawEntry.AsGodotDictionary();
                if (!roleData.ContainsKey("role") || !roleData.ContainsKey("faction"))
                {
                    GD.PrintErr($"❌ [AssignRoles] userId={targetUserId} に 'role' または 'faction' がありません。Keys=[{string.Join(", ", roleData.Keys)}], Raw={roleData}");
                    continue;
                }

                uint assignedRole = roleData["role"].AsUInt32();
                uint assignedFaction = roleData["faction"].AsUInt32();

                scene.AllPlayerRoles[targetUserId] = assignedRole;

                Node victoryManager = scene.GetNode<Node>("VictoryManager");
                if (victoryManager != null)
                {
                    victoryManager.Call("update_player_status", targetUserId, assignedRole, assignedFaction, true);
                    if (targetUserId == myUserId)
                    {
                        victoryManager.Call("start_game");
                    }
                }

                if (targetUserId == myUserId)
                {
                    roleState.ApplyRole(assignedRole, assignedFaction);
                }

                if (_connection != null)
                {
                    sendTasks.Add(SendRoleWithRetryAsync(targetUserId, assignedRole, assignedFaction));
                }
            }

            if (sendTasks.Count > 0)
            {
                await Task.WhenAll(sendTasks);
            }

            return;
        }

        private async Task SendRoleWithRetryAsync(string targetUserId, uint role, uint faction)
        {
            for (byte retry = 0; retry < 10; retry++)
            {
                if (_connection == null || !_connection.IsJoinedChannel)
                {
                    if (_connection != null)
                    {
                        await _connection.EnsureConnectedAsync();
                    }
                    await Task.Delay(1000);
                    continue;
                }

                try
                {
                    await RealtimeBroadcaster.SendRoleAsync(_connection, targetUserId, role, faction);
                    return;
                }
                catch (Exception)
                {
                    if (_connection != null)
                    {
                        await _connection.EnsureConnectedAsync();
                    }
                    await Task.Delay(1000);
                }
            }
            GD.PrintErr($"❌ [SendRoleWithRetry] ({targetUserId}) への役職送信に失敗しました。");
        }
    }
}