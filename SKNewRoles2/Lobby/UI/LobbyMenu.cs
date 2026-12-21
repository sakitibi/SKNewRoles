using Godot;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using SKNewRoles2.Lobby.JOIN.Services.Realtime;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;
using SKNewRoles2.SNRSystem.OreUI;


namespace SKNewRoles2.Lobby.UI
{
	public partial class LobbyMenu : Control
	{
		public event Action ResumeRequested;

		[Export] private PackedScene _roleAssignSettingScene;

		public Button PrivacyToggleButton;
		public Button LeaveButton;
		public Button StartGameButton;
		public Button RoleAssignButton;
		internal static bool isLobby = false;

		private RoomUI _roomUI;
		private LobbyRoom _lobbyRoom;
		private CanvasLayer _canvasLayer;
		private OreUIButtonAnimation _oreUIButtonAnimation;
		private RoleAssignSettingUI _roleAssignUI;
		private bool _isLobbyInitialized = false;
		private bool isHost;
		internal static Dictionary<uint, ushort> RoleAssignSetting = [];

		public override void _Ready()
		{
			GD.Print("🖥️ [LobbyMenu] メニューシーンが _Ready になりました。");
			_canvasLayer = GetNode<CanvasLayer>("CanvasLayer");
			PrivacyToggleButton = GetNode<Button>("CanvasLayer/PrivacyToggleButton");
			LeaveButton = GetNode<Button>("CanvasLayer/LeaveButton");
			StartGameButton = GetNode<Button>("CanvasLayer/StartGameButton");
			RoleAssignButton = GetNode<Button>("CanvasLayer/RoleAssignSettingButton");
			_oreUIButtonAnimation = GetNode<OreUIButtonAnimation>("ButtonAnimation");

			isHost = SessionManager.Instance != null && SessionManager.Instance.IsHost;

			_oreUIButtonAnimation.SetupButtonAnimation(PrivacyToggleButton);
			_oreUIButtonAnimation.SetupButtonAnimation(LeaveButton);
			_oreUIButtonAnimation.SetupButtonAnimation(StartGameButton);
			_oreUIButtonAnimation.SetupButtonAnimation(RoleAssignButton);

			OreUiThemeHelper.ApplyOreUiTheme(PrivacyToggleButton, OreUiButtonVariant.Destructive);
			OreUiThemeHelper.ApplyOreUiTheme(LeaveButton, OreUiButtonVariant.Destructive);
			OreUiThemeHelper.ApplyOreUiTheme(StartGameButton, OreUiButtonVariant.Primary);
			OreUiThemeHelper.ApplyOreUiTheme(RoleAssignButton, OreUiButtonVariant.Secondary);

			Input.MouseMode = Input.MouseModeEnum.Visible;
			if (!isLobby)
			{
				if (PrivacyToggleButton != null) PrivacyToggleButton?.Disabled = true;
				if (StartGameButton != null) StartGameButton?.Disabled = true;
				if (RoleAssignButton != null) RoleAssignButton?.Disabled = true;
			}

			if (isHost)
			{
				RoleAssignSetting = RoleAssignStorage.LoadFromFile();
			}
		}

		public void InitMenu(RoomUI roomUI, LobbyRoom lobbyRoom)
		{
			isLobby = true;
			_roomUI = roomUI;
			_lobbyRoom = lobbyRoom;

			bool isHost = SessionManager.Instance != null && SessionManager.Instance.IsHost;
			GD.Print($"🖥️ [LobbyMenu] InitMenu (Lobby) 呼び出し: IsHost={isHost}, _isTransitioning={_lobbyRoom?._isTransitioning}");

			if (!_isLobbyInitialized)
			{
				if (PrivacyToggleButton != null && _roomUI != null)
				{
					PrivacyToggleButton?.Pressed += _roomUI.OnPrivacyToggleButtonPressed;
				}

				if (StartGameButton != null)
				{
					StartGameButton?.Pressed += OnStartGameButtonPressed;
				}

				if (LeaveButton != null)
				{
					LeaveButton?.Pressed += OnLeaveButtonPressed;
				}

				if (RoleAssignButton != null)
				{
					RoleAssignButton?.Pressed += OnRoleAssignButtonPressed;
				}

				_isLobbyInitialized = true;
			}

			if (PrivacyToggleButton != null)
			{
				PrivacyToggleButton.Visible = true;
				PrivacyToggleButton.Disabled = !isHost;
			}

			if (StartGameButton != null)
			{
				StartGameButton.Visible = true;
				StartGameButton.Disabled = !isHost;
			}

			if (RoleAssignButton != null)
			{
				RoleAssignButton.Visible = true;
				RoleAssignButton.Disabled = !isHost;
			}

			if (LeaveButton != null)
			{
				LeaveButton.Visible = true;
				LeaveButton.Disabled = false;
			}

			if (_roomUI != null && SessionManager.Instance != null)
			{
				_ = _roomUI.UpdatePrivacyButtonVisual(SessionManager.Instance.IsPublic);
			}
		}

		private void OnRoleAssignButtonPressed()
		{
			bool isHost = SessionManager.Instance != null && SessionManager.Instance.IsHost;
			if (!isLobby || !isHost || (RoleAssignButton != null && RoleAssignButton.Disabled))
			{
				GD.Print("⚠️ [LobbyMenu] 役職設定画面を開く条件を満たしていません。");
				return;
			}

			SetMenuVisible(false);
			ShowRoleAssignSettingUI();
			RoleAssignSettingUI.IsRoleAssignSettingUIOpen = true;
			Input.MouseMode = Input.MouseModeEnum.Visible;
		}

		private void ShowRoleAssignSettingUI()
		{
			if (_roleAssignUI == null || !IsInstanceValid(_roleAssignUI))
			{
				if (_roleAssignSettingScene != null)
				{
					_roleAssignUI = _roleAssignSettingScene.Instantiate<RoleAssignSettingUI>();
				}
				else
				{
					_roleAssignUI = new();
				}

				_roleAssignUI.TreeExited += OnRoleAssignUIClosed;
				GetTree()?.CurrentScene?.AddChild(_roleAssignUI);
			}

			_roleAssignUI.Visible = true;
		}

		private void OnRoleAssignUIClosed()
		{
			if (_roleAssignUI != null)
			{
				_roleAssignUI?.TreeExited -= OnRoleAssignUIClosed;
				_roleAssignUI = null;
			}

			if (IsInstanceValid(this) && isLobby)
			{
				SetMenuVisible(true);
				RoleAssignSettingUI.IsRoleAssignSettingUIOpen = false;
			}
		}

		private void SetMenuVisible(bool visible)
		{
			Visible = visible;
			if (_canvasLayer != null && IsInstanceValid(_canvasLayer))
			{
				_canvasLayer.Visible = visible;
			}
		}

		private async void OnStartGameButtonPressed()
		{
			bool isHost = SessionManager.Instance != null && SessionManager.Instance.IsHost;
			bool isTransitioning = _lobbyRoom != null && _lobbyRoom._isTransitioning;
			GD.Print($"🖱️ [LobbyMenu] スタートボタンが押されました: IsHost={isHost}, _isTransitioning={isTransitioning}, Disabled={StartGameButton?.Disabled}");

			if (!isHost)
			{
				GD.Print("⚠️ [LobbyMenu] ホストではないためゲーム開始できません。");
				return;
			}

			if (_lobbyRoom == null)
			{
				GD.PrintErr("❌ [LobbyMenu] _lobbyRoom が null です。");
				return;
			}

			if (isTransitioning)
			{
				GD.Print("⚠️ [LobbyMenu] すでに遷移処理中（_isTransitioning == true）のため無視されました。");
				return;
			}

			RealtimeLobbySender.LobbySendStartGame();
			await _lobbyRoom.TriggerCountdownAndTransition();
		}

		private async void OnLeaveButtonPressed()
		{
			GD.Print("🖱️ [LobbyMenu] 退出ボタンが押されました。");
			RealtimeLobbySender.LobbySendLeave();
			if (_lobbyRoom != null && LeaveButton != null)
			{
				await LobbyNavigation.LeaveLobbyAsync(GetTree(), LeaveButton, _lobbyRoom.CleanupEventsPublic);
			}
		}

		public void InitMenuForGame(RealtimeConnection connection, string myPlayerId)
		{
			isLobby = false;
			GD.Print("🖥️ [LobbyMenu] InitMenuForGame (MainGame) が呼び出されました。");

			if (PrivacyToggleButton != null) PrivacyToggleButton?.Visible = false;
			if (StartGameButton != null) StartGameButton?.Visible = false;
			if (RoleAssignButton != null) RoleAssignButton?.Visible = false;

			if (LeaveButton != null)
			{
				LeaveButton?.Pressed += async () => {
					GD.Print("🖱️ [LobbyMenu] ゲーム本番から退出します。退出ブロードキャストを送信します。");

					Node currentScene = GetTree()?.CurrentScene;
					Node victoryManager = currentScene?.GetNode<Node>("VictoryManager");
					if (victoryManager != null && !string.IsNullOrEmpty(myPlayerId))
					{
						victoryManager.Call("remove_player", myPlayerId);
						GD.Print($"[LobbyMenu] VictoryManager からプレイヤーを削除しました: {myPlayerId}");
					}

					if (connection != null && !string.IsNullOrEmpty(myPlayerId))
					{
						await RealtimeBroadcaster.SendLeaveAsync(connection, myPlayerId);
						await Task.Delay(100);
					}

					LobbyNavigation.LeaveLobbyCleanup(GetTree(), () => {}, "res://Scenes/LobbySelect.tscn");
				};
			}
		}

		public override void _UnhandledInput(InputEvent @event)
		{
			if (@event.IsActionPressed("ui_cancel"))
			{
				GD.Print("🔑 [LobbyMenu] メニュー内でESCキー（ui_cancel）を検知しました。ResumeRequested を発火します。");
				ResumeRequested?.Invoke();
				GetViewport().SetInputAsHandled();
			}
		}
	}
}
