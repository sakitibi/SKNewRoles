using Godot;
using System;
using System.Collections.Generic;
using System.IO;
using System.Text.Json;

namespace SKNewRoles2.Lobby.UI
{
	public sealed class RoleAssignStorage
	{
		private const string SavePathGodot = "user://game_asset/role_assign_settings.json";

		private static readonly JsonSerializerOptions SerializerOptions = new()
		{
			WriteIndented = true
		};

		public static bool SaveToFile(Dictionary<uint, ushort> assignments)
		{
			try
			{
				string fullPath = ProjectSettings.GlobalizePath(SavePathGodot);
				string directory = Path.GetDirectoryName(fullPath);
				if (!string.IsNullOrEmpty(directory) && !Directory.Exists(directory))
				{
					Directory.CreateDirectory(directory);
				}

				string json = JsonSerializer.Serialize(assignments ?? [], SerializerOptions);
				File.WriteAllText(fullPath, json);

				LobbyMenu.RoleAssignSetting = assignments;

				GD.Print($"💾 [RoleAssignSettingUI] 役職アサイン設定を保存しました: {fullPath}");
				return true;
			}
			catch (Exception ex)
			{
				GD.PrintErr($"❌ [RoleAssignSettingUI] 設定ファイルの書き出しに失敗しました: {ex.Message}");
				return false;
			}
		}

		public static Dictionary<uint, ushort> LoadFromFile()
		{
			try
			{
				string fullPath = ProjectSettings.GlobalizePath(SavePathGodot);
				if (!File.Exists(fullPath))
				{
					return new Dictionary<uint, ushort>
					{
						[RoleAssignRoleIds.FortuneTeller] = 1,
						[RoleAssignRoleIds.Witch] = 1
					};
				}

				string json = File.ReadAllText(fullPath);
				Dictionary<uint, ushort> loaded = JsonSerializer.Deserialize<Dictionary<uint, ushort>>(json);
				return loaded ?? [];
			}
			catch (Exception ex)
			{
				GD.PrintErr($"⚠️ [RoleAssignSettingUI] 設定ファイルの読み込みに失敗しました: {ex.Message}");
				return [];
			}
		}
	}
}