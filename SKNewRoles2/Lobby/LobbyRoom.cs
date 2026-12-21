using Godot;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using SKNewRoles2.Lobby.JOIN.Services.Realtime;
using SKNewRoles2.Lobby.UI;
using SKNewRoles2.Game.BGM;
using SKNewRoles2.SessionManagerSystem;

namespace SKNewRoles2.Lobby
{
	public partial class LobbyRoom : Node3D
	{
		internal Label RoomInfoLabel;

		[Export] private PackedScene _lobbyMenuScene;
		[Export] private PackedScene _roleAssignSettingScene;

		internal Dictionary<string, Node3D> _otherPlayers = [];
		private readonly Dictionary<string, Dictionary<string, string>> _remotePlayerSkins = [];

		private PackedScene playerPrefab;
		private PackedScene _dummyPlayerPrefab;
		private LobbyMyPlayerManager _myPlayerManager;
		private LobbyRemotePlayerManager _remotePlayerManager;
		private LobbyPlayerSkinSyncHandler _skinSyncHandler;
		private LobbyMenuManager _menuManager;
		private RoomUI _roomUIInstance;
		private RoleAssignSettingUI _roleAssignUI;
		internal bool _isTransitioning = false;
		private bool _eventsRegistered = false;
		private readonly BGMManager _bgmManager = new();

		public Color GrassBlockColor { get; set; } = new(0.3f, 0.85f, 0.15f, 1.0f);

		public override async void _Ready()
		{
			GD.Print("🏠 [LobbyRoom] LobbyRoom が _Ready になりました。");
			_isTransitioning = false;
			RoomInfoLabel = GetNode<Label>("%RoomInfoLabel");

			if (ResourceLoader.Exists("res://Scenes/Prefabs/Player.tscn"))
			{
				playerPrefab = GD.Load<PackedScene>("res://Scenes/Prefabs/Player.tscn");
			}

			_dummyPlayerPrefab = ResourceLoader.Exists("res://Scenes/Prefabs/LobbyPlayerDummy.tscn")
				? GD.Load<PackedScene>("res://Scenes/Prefabs/LobbyPlayerDummy.tscn")
				: playerPrefab;

			_myPlayerManager = new(this, playerPrefab);
			_remotePlayerManager = new(this, _dummyPlayerPrefab, _otherPlayers);
			_skinSyncHandler = new(_remotePlayerSkins, _otherPlayers);

			_roomUIInstance = new(this);
			_menuManager = new(this, _lobbyMenuScene, _myPlayerManager);

			LobbyMenu.isLobby = true;

			RegisterEvents();
			await LobbyRealtimeHelper.RegisterListeners(OnRoomSettingsChangedFromServer, OnRemotePlayerTransformReceived);

			_roomUIInstance.UpdateRoomInfoUI();
			LobbyMeshUtility.ApplyTriplanarToAllMeshes(this);

			await _myPlayerManager.SpawnAndSetupPlayerAsync(GrassBlockColor);
			_bgmManager?.StopBgm();

			Input.MouseMode = Input.MouseModeEnum.Captured;
		}

		private void RegisterEvents()
		{
			if (_eventsRegistered) return;
			RealtimeEvents.OnGameStartReceived += HandleGameStartReceived;
			RealtimeEvents.OnPlayerLeaveReceived += OnRemotePlayerLeaveReceived;
			RealtimeEvents.OnPlayerSkinReceived += _skinSyncHandler.OnRemotePlayerSkinReceived;
			RealtimeEvents.OnPlayerUsernameReceived += OnPlayerUsernameReceived;
			RealtimeEvents.OnRoleAssignSettingReceived += OnRoleAssignSettingReceived;
			_eventsRegistered = true;
		}

		public override void _UnhandledInput(InputEvent @event)
		{
			if (@event.IsActionPressed("ui_cancel") && !RoleAssignSettingUI.IsRoleAssignSettingUIOpen)
			{
				GD.Print("🔑 [LobbyRoom] ESCキー（ui_cancel）を検出しました。ToggleMenuを呼び出します。");
				_menuManager.ToggleMenu(_roomUIInstance);
				GetViewport().SetInputAsHandled();
			}
		}

		private void HandleGameStartReceived()
		{
			_ = TriggerCountdownAndTransition();
		}

		public async Task TriggerCountdownAndTransition()
		{
			if (_isTransitioning || !IsInstanceValid(this) || !IsInsideTree()) return;
			_isTransitioning = true;

			try
			{
				CloseRoleAssignSettingUI();
				_menuManager?.DestroyMenu(_roomUIInstance);

				await LobbyCountdownManager.StartCountdownAndTransitionAsync(
					this,
					null,
					null,
					_otherPlayers.Keys,
					CleanupEvents
				);
			}
			catch (Exception ex)
			{
				GD.PrintErr($"❌ [LobbyRoom] ゲーム開始遷移中に例外が発生しました: {ex.Message}");
				_isTransitioning = false;
			}
		}

		private void OnRoomSettingsChangedFromServer()
		{
			if (_isTransitioning || !IsInstanceValid(this) || !IsInsideTree()) return;
			_roomUIInstance.OnRoomSettingsChangedFromServer();
		}

		private void OnRemotePlayerTransformReceived(string playerId, float px, float py, float pz, float rx, float ry, float rz)
		{
			_remotePlayerManager.HandleTransformReceived(
				playerId, px, py, pz, rx, ry, rz,
				async (id, x, y, z, rxVal, ryVal, rzVal) =>
				{
					await _remotePlayerManager.SpawnRemotePlayerAsync(
						id, x, y, z, rxVal, ryVal, rzVal,
						_remotePlayerSkins,
						_myPlayerManager?.MyPlayerInstance
					);

					_ = LobbyPlayerSkinSyncHandler.SendMySkinResyncAsync(_myPlayerManager?.MyPlayerInstance);

					await Task.Delay(500);
					string username = SessionManager.Instance?.CurrentSession?.User?.UserName
									?? SessionManager.Instance?.CurrentSession?.User?.Email
									?? "Guest";
					_ = RealtimeLobbySender.LobbySendUsernameBroadcast(username);
				}
			);
		}

		private void OnRemotePlayerLeaveReceived(string playerId)
		{
			if (_otherPlayers.TryGetValue(playerId, out Node3D playerNode))
			{
				if (IsInstanceValid(playerNode))
				{
					playerNode.QueueFree();
				}
				_otherPlayers.Remove(playerId);
			}

			if (_remotePlayerSkins.Remove(playerId))
			{
				GD.Print($"🧹 [LobbyRoom] リモートプレイヤーのスキンデータを削除しました: {playerId}");
			}
		}

		private void OnPlayerUsernameReceived(string playerId, string username)
		{
			if (string.IsNullOrEmpty(playerId) || string.IsNullOrEmpty(username)) return;

			Node lobbyManagerNode = GetNodeOrNull<Node>("LobbyManager");

			if (lobbyManagerNode != null && lobbyManagerNode.HasMethod("update_remote_player_username"))
			{
				lobbyManagerNode.Call("update_remote_player_username", playerId, username);
			}
			else
			{
				GD.PrintErr($"⚠️ [OnPlayerUsernameReceived] LobbyManager が見つからないためユーザー名を保存できません: {playerId} -> {username}");
			}
		}

		private void OnRoleAssignSettingReceived(Dictionary<uint, ushort> roleAssignSetting)
		{
			if (roleAssignSetting.Count == 0) return;
			RoleAssignStorage.SaveToFile(roleAssignSetting);
		}

		private void ShowRoleAssignSettingUI()
		{
			if (_roleAssignUI == null || !IsInstanceValid(_roleAssignUI))
			{
				_roleAssignUI = _roleAssignSettingScene != null
					? _roleAssignSettingScene.Instantiate<RoleAssignSettingUI>()
					: new();

				_roleAssignUI.CloseRequested += OnRoleAssignUIClosed;
				_roleAssignUI.TreeExited += OnRoleAssignUIClosed;
				GetTree()?.CurrentScene?.AddChild(_roleAssignUI);
			}

			_roleAssignUI.Visible = true;
		}

		private void CloseRoleAssignSettingUI()
		{
			if (_roleAssignUI == null) return;

			_roleAssignUI.CloseRequested -= OnRoleAssignUIClosed;
			_roleAssignUI.TreeExited -= OnRoleAssignUIClosed;

			if (IsInstanceValid(_roleAssignUI))
			{
				_roleAssignUI.QueueFree();
			}

			_roleAssignUI = null;
		}

		private void OnRoleAssignUIClosed()
		{
			if (_roleAssignUI != null)
			{
				_roleAssignUI.CloseRequested -= OnRoleAssignUIClosed;
				_roleAssignUI.TreeExited -= OnRoleAssignUIClosed;
				_roleAssignUI = null;
			}

			if (IsInstanceValid(this) && LobbyMenu.isLobby && !_isTransitioning)
			{
				_menuManager?.ToggleMenu(_roomUIInstance);
				Input.MouseMode = Input.MouseModeEnum.Visible;
			}
		}

		public void LeaveLobbyForced()
		{
			RealtimeLobbySender.LobbySendLeave();
			LobbyNavigation.LeaveLobbyCleanup(GetTree(), CleanupEvents);
		}

		public void CleanupEventsPublic() => CleanupEvents();

		private async void CleanupEvents()
		{
			CloseRoleAssignSettingUI();

			if (!_eventsRegistered) return;
			_eventsRegistered = false;

			RealtimeEvents.OnGameStartReceived -= HandleGameStartReceived;
			RealtimeEvents.OnPlayerLeaveReceived -= OnRemotePlayerLeaveReceived;
			RealtimeEvents.OnPlayerUsernameReceived -= OnPlayerUsernameReceived;
			RealtimeEvents.OnRoleAssignSettingReceived -= OnRoleAssignSettingReceived;

			if (_skinSyncHandler != null)
			{
				RealtimeEvents.OnPlayerSkinReceived -= _skinSyncHandler.OnRemotePlayerSkinReceived;
			}

			await LobbyRealtimeHelper.UnregisterListeners(OnRoomSettingsChangedFromServer, OnRemotePlayerTransformReceived);
			_otherPlayers.Clear();
			_remotePlayerSkins.Clear();
		}

		public override void _ExitTree()
		{
			try
			{
				RealtimeLobbySender.LobbySendLeave();
			}
			catch { }
			CleanupEvents();
			base._ExitTree();
		}

		protected override void Dispose(bool disposing)
		{
			if (disposing)
			{
				CleanupEvents();
			}
			base.Dispose(disposing);
		}
	}
}