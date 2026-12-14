using Godot.Collections;
using System;

namespace SKNewRoles2.Game.Role
{
    public class GameRoleState
    {
        /// <summary>
        /// クライアントの役職Id
        /// </summary>
        public uint MyRole { get; set; } = 0;
        /// <summary>
        /// クライアントの陣営Id
        /// </summary>
        public uint MyFaction { get; set; } = 0;
        public bool HasRoleReceived { get; set; } = false;
        /// <summary>
        /// 各役職を何人アサインするか
        /// </summary>
        public Dictionary RoleCountsDict { get; set; } = [];
        /// <summary>
        /// 各役職の所属する陣営
        /// </summary>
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