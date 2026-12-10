using Godot;
using System.Collections.Generic;

namespace SKNewRoles2.Game.UI
{
	public partial class GameOverUI : Control
	{
		private Label _winningFactionLabel;
		private VBoxContainer _playerListContainer;
		private Button _backToLobbyButton;

		public override void _Ready()
		{
			_winningFactionLabel = GetNode<Label>("WinningFactionLabel");
			_playerListContainer = GetNode<VBoxContainer>("ScrollContainer/PlayerListContainer");
			_backToLobbyButton = GetNode<Button>("BackToLobbyButton");

			if (_backToLobbyButton != null)
			{
				_backToLobbyButton?.Pressed += OnBackToLobbyPressed;
			}

			Visible = false;
		}

		public void ShowGameOver(int winningFactionId, Dictionary<string, PlayerStatusInfo> playersStatus)
		{
			string winningFactionName;
			
			if (winningFactionId == -1)
			{
				winningFactionName = "引き分け";
			}
			else
			{
				winningFactionName = RoleInfo.GetFactionName((uint)winningFactionId);
			}

			if (_winningFactionLabel != null)
			{
				_winningFactionLabel.Text = $"{winningFactionName}";
				GD.Print($"[GameOverUI] 勝者陣営ラベルを更新しました: {winningFactionName}");
			}
			else
			{
				GD.PrintErr("❌ [GameOverUI] _winningFactionLabel が null です。シーンのノードパスを確認してください。");
			}

			// プレイヤーリストの処理
			if (_playerListContainer != null)
			{
				foreach (Node child in _playerListContainer.GetChildren())
				{
					child.QueueFree();
				}

				foreach (KeyValuePair<string, PlayerStatusInfo> kvp in playersStatus)
				{
					string playerId = kvp.Key;
					PlayerStatusInfo status = kvp.Value;

					string playerName = !string.IsNullOrEmpty(status.PlayerName) ? status.PlayerName : playerId;
					string factionName = RoleInfo.GetFactionName(status.Faction);
					string roleName = RoleInfo.GetRoleName(status.Role);
					string aliveStatus = status.IsAlive ? "生存" : "死亡";

					Label itemLabel = new()
					{
						Text = $"プレイヤー: {playerName} | 陣営: {factionName} | 役職: {roleName} | 状態: {aliveStatus}"
					};
					_playerListContainer.AddChild(itemLabel);
				}
			}

			Visible = true;
			MoveToFront();
			Input.MouseMode = Input.MouseModeEnum.Visible;
		}
			private void OnBackToLobbyPressed()
			{
				if (_backToLobbyButton != null)
				{
					_backToLobbyButton?.Disabled = true;
				}

				Visible = false;
				GD.Print("[GameOverUI] LobbyRoom3Dへ戻ります。");

				GetTree().ChangeSceneToFile("res://Scenes/LobbyRoom3D.tscn");
			}
	}

	public class PlayerStatusInfo
	{
		public string PlayerName { get; set; }
		public uint Role { get; set; }
		public uint Faction { get; set; }
		public bool IsAlive { get; set; }
	}
}