using Godot;
using SKNewRoles2.Game.Role;
using System.Collections.Generic;
using System.Linq;

namespace SKNewRoles2.Game.UI
{
	public partial class GameOverUI : Control
	{
		private Label _winningFactionLabel;
		private VBoxContainer _playerListContainer;
		private Button _backToLobbyButton;

		private static readonly Font BuiltInDefaultFont = GD.Load<Font>("res://Fonts/UDDigiKyokashoProN-Regular.ttf");
		private static Font _activeFont = BuiltInDefaultFont;
		private static int? _activeFontSize = null;

		/// <summary>
		/// 陣営カラー辞書
		/// </summary>
		public static Dictionary<uint, Color> FactionColors { get; } = new()
		{
			{ 0u, new(0.35f, 0.85f, 0.45f) },
			{ 1u, new(0.95f, 0.35f, 0.35f) }
		};

		public override void _Ready()
		{
			_winningFactionLabel = GetNode<Label>("WinningFactionLabel");
			_playerListContainer = GetNode<VBoxContainer>("ScrollContainer/PlayerListContainer");
			_backToLobbyButton = GetNode<Button>("BackToLobbyButton");

			if (_backToLobbyButton != null)
			{
				_backToLobbyButton?.Pressed += OnBackToLobbyPressed;
			}

			ApplyFontToLabel(_winningFactionLabel);
			Visible = false;
		}

		/// <summary>
		/// ゲーム本体・MODからカラーを登録または上書きします。
		/// </summary>
		public static void RegisterFactionColor(uint factionId, Color color)
		{
			FactionColors[factionId] = color;
		}

		/// <summary>
		/// MODからカスタムフォント（および任意のフォントサイズ）を設定します。
		/// </summary>
		public void SetCustomFont(Font font, int? fontSize = null)
		{
			_activeFont = font ?? BuiltInDefaultFont;
			_activeFontSize = fontSize;
			ApplyFontToLabel(_winningFactionLabel);

			if (_playerListContainer != null)
			{
				foreach (Node child in _playerListContainer.GetChildren())
				{
					if (child is Label lbl)
					{
						ApplyFontToLabel(lbl);
					}
				}
			}
		}

		/// <summary>
		/// リソースパスからカスタムフォントを読み込んで適用します。
		/// </summary>
		public bool TrySetCustomFontFromPath(string resourcePath, int? fontSize = null)
		{
			if (string.IsNullOrWhiteSpace(resourcePath)) return false;

			Font loaded = GD.Load<Font>(resourcePath);
			if (loaded == null)
			{
				GD.PrintErr($"⚠️ [GameOverUI] カスタムフォントの読み込みに失敗しました: {resourcePath}");
				return false;
			}

			SetCustomFont(loaded, fontSize);
			return true;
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
				ApplyFontToLabel(_winningFactionLabel);

				if (winningFactionId >= 0)
				{
					uint winId = (uint)winningFactionId;
					_winningFactionLabel.AddThemeColorOverride("font_color", GetFactionColor(winId));
				}
				else
				{
					_winningFactionLabel.AddThemeColorOverride("font_color", Colors.White);
				}

				GD.Print($"[GameOverUI] 勝者陣営ラベルを更新しました: {winningFactionName}");
			}
			else
			{
				GD.PrintErr("❌ [GameOverUI] _winningFactionLabel が null です。シーンのノードパスを確認してください。");
			}

			if (_playerListContainer != null)
			{
				foreach (Node child in _playerListContainer.GetChildren())
				{
					child.QueueFree();
				}

				if (playersStatus != null)
				{
					IEnumerable<IGrouping<ResultGroupKey, ResultGroup>> groupedByRole = playersStatus
						.Select(kvp => new ResultGroup
						{
							PlayerId = kvp.Key,
							Status = kvp.Value,
							DisplayName = !string.IsNullOrEmpty(kvp.Value.PlayerName) ? kvp.Value.PlayerName : kvp.Key
						})
						.GroupBy(entry => new ResultGroupKey
						{
							Role = entry.Status.Role,
							Faction = entry.Status.Faction
						});

					foreach (IGrouping<ResultGroupKey, ResultGroup> group in groupedByRole)
					{
						string roleName = RoleInfo.GetRoleName(group.Key.Role);

						// 該当プレイヤー全員と生存状態
						string playersText = string.Join(", ", group.Select(p =>
						{
							string pAlive = p.Status.IsAlive ? "生存" : "死亡";
							return $"{p.DisplayName}({pAlive})";
						}));

						bool allAlive = group.All(p => p.Status.IsAlive);
						bool allDead = group.All(p => !p.Status.IsAlive);
						string aliveStatus = allAlive ? "生存" : (allDead ? "死亡" : "生存/死亡");

						Label itemLabel = new()
						{
							Text = $"{roleName} {playersText} {aliveStatus}",
						};
						itemLabel.AddThemeColorOverride("font_color", GetFactionColor(group.Key.Faction));
						ApplyFontToLabel(itemLabel);
						_playerListContainer.AddChild(itemLabel);
					}
				}
			}

			Visible = true;
			MoveToFront();
			Input.MouseMode = Input.MouseModeEnum.Visible;
		}

		private static void ApplyFontToLabel(Label label)
		{
			if (label == null) return;

			if (_activeFont != null)
			{
				label.AddThemeFontOverride("font", _activeFont);
			}

			if (_activeFontSize.HasValue && _activeFontSize.Value > 0)
			{
				label.AddThemeFontSizeOverride("font_size", _activeFontSize.Value);
			}
		}

		private static Color GetFactionColor(uint factionId = 0)
		{
			if (FactionColors.TryGetValue(factionId, out Color color))
			{
				return color;
			}

			return Color.FromHsv(factionId * 137u % 360u / 360.0f, 0.65f, 0.95f, 1.0f);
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
}