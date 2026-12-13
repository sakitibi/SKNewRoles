using System;

namespace SKNewRoles2.Game.Role
{
    public struct PlayerStatusInfo
	{
		public string PlayerName { get; set; }
		public uint Role { get; set; }
		public uint Faction { get; set; }
		public bool IsAlive { get; set; }
	}

    public class ResultGroupKey
    {
        public uint Role { get; set; }
        public uint Faction { get; set; }

        public override bool Equals(object obj)
        {
            if (obj is ResultGroupKey other)
                return Role == other.Role && Faction == other.Faction;

            return false;
        }

        public override int GetHashCode()
            => HashCode.Combine(Role, Faction);
    }

    public struct ResultGroup
    {
        public string PlayerId { get; set; }
        public PlayerStatusInfo Status { get; set; }
        public string DisplayName { get; set; }
    }
}