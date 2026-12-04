using Godot.Collections;
using System;

namespace SKNewRoles2.Game.Role
{
    public class GameRoleState
    {
        public uint MyRole { get; set; } = 0;
        public uint MyFaction { get; set; } = 0;
        public bool HasRoleReceived { get; set; } = false;
        
        public Dictionary RoleCountsDict { get; set; } = [];
        public Dictionary RoleFactionsDict { get; set; } = [];

        public event Action<uint, uint> OnRoleApplied;

        public void ApplyRole(uint roleId, uint factionId)
        {
            MyRole = roleId;
            MyFaction = factionId;
            HasRoleReceived = true;
            OnRoleApplied?.Invoke(MyRole, MyFaction);
        }
    }
}