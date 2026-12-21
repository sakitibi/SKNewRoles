namespace SKNewRoles2.Lobby.UI
{
	public static class RoleAssignRoleIds
	{
		public const uint FortuneTeller = 2u;
		public const uint Witch = 1u;
	}

	public sealed class RoleAssignEntryDefinition
	{
		public uint RoleId { get; init; }
		public string DisplayName { get; init; }
		public ushort DefaultCount { get; init; } = 0;
		public int MinValue { get; init; } = 0;
		public int MaxValue { get; init; } = 5;
		public bool IsModRole { get; init; }
	}
}