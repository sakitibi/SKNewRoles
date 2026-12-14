using Godot;
using Godot.Collections;
using System;
using System.Threading.Tasks;
using SKNewRoles2.Game.Network;
using SKNewRoles2.SessionManagerSystem;

namespace SKNewRoles2.Game.Role
{
    public partial class GameRoleManager(MainGameScene scene) : Node
    {
        private Node _roleManagerCpp;
        private RealtimeConnection _connection;
        
        private readonly GameRoleState _roleState = new();
        private RoleAssignmentService _assignmentService;

        public uint MyRole => _roleState.MyRole;
        public uint MyFaction => _roleState.MyFaction;
        public bool HasRoleReceived => _roleState.HasRoleReceived;
        
        public Dictionary RoleCountsDict
        {
            get => _roleState.RoleCountsDict;
            set => _roleState.RoleCountsDict = value;
        }
        
        public Dictionary RoleFactionsDict
        {
            get => _roleState.RoleFactionsDict;
            set => _roleState.RoleFactionsDict = value;
        }

        public event Action<uint, uint> OnRoleApplied
        {
            add => _roleState.OnRoleApplied += value;
            remove => _roleState.OnRoleApplied -= value;
        }

        public void Initialize(Node roleManagerCppNode, RealtimeConnection connection)
        {
            _roleManagerCpp = roleManagerCppNode;
            _connection = connection;
            _assignmentService = new RoleAssignmentService(scene, _connection);

            if (_connection != null)
            {
                _connection.OnRoleAssignedReceived += OnRoleAssignedReceived;
                GD.Print("✅ [GameRoleManager] イベントを購読しました。");
            }
        }

        public async Task AssignRolesToAllPlayers(string myUserId)
        {
            await _assignmentService.AssignRolesAsync(_roleManagerCpp, myUserId, _roleState);
        }

        public async Task<bool> WaitForRoleAssignedAsync(int timeoutMs = 15000, int checkIntervalMs = 200)
        {
            int maxLoop = timeoutMs / checkIntervalMs;
            int loopCheck = 0;

            while (!HasRoleReceived && loopCheck < maxLoop)
            {
                _connection?.Poll();
                await Task.Delay(checkIntervalMs);
                loopCheck++;
            }

            return HasRoleReceived;
        }

        private void OnRoleAssignedReceived(string targetUserId, uint roleId, uint factionId)
        {
            string myUserId = GetMyUserId();
            scene.AllPlayerRoles[targetUserId] = roleId;
            if (targetUserId != myUserId && !string.IsNullOrEmpty(targetUserId)) return;
            if (HasRoleReceived) return;

            _roleState.ApplyRole(roleId, factionId);
            GD.Print($"✨ [OnRoleAssignedReceived] 役職適用成功: Role={MyRole}, Faction={MyFaction}");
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
                _connection?.OnRoleAssignedReceived -= OnRoleAssignedReceived;
            }
        }
    }
}