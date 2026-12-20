using Godot;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;
using SKNewRoles2.Game.Inventory;
using SKNewRoles2.Game.Player;
using SKNewRoles2.Game.BGM;
using SKNewRoles2.Game.Player.Handler;
using SKNewRoles2.Game.Inventory.Item;
using SKNewRoles2.Game.Skill;
using SKNewRoles2.Game.Skill.Students.FortuneTeller;
using SKNewRoles2.Game.Skill.Witch.Witch;
using SKNewRoles2.Game.UI;
using SKNewRoles2.Game.Role;
using SKNewRoles2.SNRSystem.OreUI;

namespace SKNewRoles2.Game
{
	public partial class MainGameScene : Node3D
	{
		private Node3D _chunkManagerCpp;
		[Export] public NodePath ChatUIPath = "UILayer/ChatUI";
		private readonly PackedScene _opponentScene = GD.Load<PackedScene>("res://Scenes/Prefabs/LobbyPlayerDummy.tscn");
		[Export] private PackedScene _menuScene;

		private GameMenuManager _menuManager;
		private MainGamePlayerHandler _playerHandler;
		private MainGameCombatHandler _combatHandler;
		private MainGameUIHandler _uiHandler;
		private MainGameNetworkHandler _networkHandler;
		private PlayerCombatSyncHandler _playerCombatSyncHandler;
		private PlayerTransformSyncHandler _playerTransformSyncHandler;
		private PlayerStatusSyncHandler _playerStatusSyncHandler;
		private MainGameVictoryHandler _victoryHandler;

		public Node3D MyPlayerInstance => _playerHandler?.MyPlayerInstance;
		public Node HealthComponent => _playerHandler?.HealthComponent;
		private Node _hotbarNode;

		private RemotePlayerManager _remotePlayerManager;
		private BGMManager _bgmManager;

		public Dictionary<string, string> Usernames { get; set; } = [];

		public GameUIController UIController => _uiController;
		private GameUIController _uiController;

		private GameRoleManager _roleManager;
		private GameRoleState _roleState;
		private HotbarManager _hotbarManager;
		private PlayerManager _playerManager;
		private PlayerSpawner _playerSpawner;
		private MainGameSceneChat _mainGameSceneChat;
		private ChatUI _chatUI;
		private FortuneTellerFT _fortuneTellerFT;
		private WitchMagic _witchMagic;
		internal Dictionary<string, uint> AllPlayerRoles { get; set; } = [];
		private Node2D _lobbyManagerNode;
		private OreUIButtonAnimation _buttonAnimation;

		public RealtimeConnection Connection => _connection;
		private readonly RealtimeConnection _connection = new();
		public Godot.Collections.Dictionary CurrentChunkBlockBiomes { get; private set; } = [];

		public int CurrentHp { get; set; } = 20;
		public int MaxHp { get; set; } = 20;
		public uint MyRole => _roleManager?.MyRole ?? 0;
		public uint MyFaction => _roleManager?.MyFaction ?? 0;
		public int CurrentHunger { get; set; } = 20;
		public int MaxHunger { get; set; } = 20;

		public Dictionary<string, ushort> GrantItemDic { get; set; } = new() {
			{"iron_axe", 1},
			{"iron_pickaxe", 1},
		};

		private readonly uint[] BGMList = [0U, 1U, 6U];

		public List<Func<Task>> CustomModLogicAsyncs { get; set; } = [];

		public override async void _Ready()
		{
			GD.Print("[_Ready] 開始");

			_buttonAnimation = GetNode<OreUIButtonAnimation>("ButtonAnimation");

			_playerCombatSyncHandler = new(this);
			_playerTransformSyncHandler = new(this);
			_playerStatusSyncHandler = new(this);

			_playerHandler = new(this);
			_uiHandler = new(this);
			_networkHandler = new(this);
			_combatHandler = new(this, _playerCombatSyncHandler);
			_playerSpawner = new(this);
			_playerManager = new(this);

			_chatUI = GetNode<ChatUI>(ChatUIPath);

			_fortuneTellerFT = new(this, _chatUI);
			_witchMagic = new(this, _playerCombatSyncHandler);

			_networkHandler.RegisterEvents(_connection);

			_bgmManager = new();
			AddChild(_bgmManager);

			_lobbyManagerNode = GetNode<Node2D>("LobbyManager");

			_mainGameSceneChat = new(this, _connection, _lobbyManagerNode);

			_uiController = new();
			AddChild(_uiController);
			await _uiController.Initialize(this);
			_uiController.SetFpsLabelPathToHud("FPSText");
			_uiController.SetLabelPathToHud("PositionText");

			_mainGameSceneChat.InitializeChatHandler();

			_roleManager = new(this);
			AddChild(_roleManager);

			_roleState = new();

			_remotePlayerManager = new();
			AddChild(_remotePlayerManager);

			_chunkManagerCpp = GetNode<Node3D>("ChunkManager");

			await _playerHandler.SpawnPlayerAsync();
			_playerHandler.SetupHungerSignal(_playerStatusSyncHandler);

			string myId = GetMyUserId();
			if (HealthComponent != null)
			{
				HealthComponent?.Connect("died", Callable.From(() =>
				{
					_victoryHandler.HandleMyPlayerDied(myId, MyRole, MyFaction);
				}));
			}

			_menuManager = new(this, _menuScene, _playerHandler, _connection, myId, _bgmManager, _buttonAnimation);
			_victoryHandler = new(this, _connection, _menuManager, _playerHandler);
			_victoryHandler.Initialize();

			await GameInitializer.InitializeAsync(
				this,
				_connection,
				_roleManager,
				_roleState,
				_remotePlayerManager,
				_opponentScene,
				_chunkManagerCpp,
				_uiController,
				_playerSpawner,
				_playerManager
			);

			LoadUsernamesFromLobbyManager();

			_hotbarManager = GetNode<HotbarManager>("HotbarManager");
			_hotbarNode = GetNode<Node>("Hotbar");
			if (_hotbarManager != null)
			{
				_hotbarManager.Initialize(this, _hotbarNode);
			}
			else
			{
				GD.PrintErr("❌ [MainGameScene] HotbarManager ノードが見つかりません。");
			}

			ItemData witchMagicSkill = ItemDatabase.Instance.GetItem("witch_magic_skill");
			witchMagicSkill.OnUseAction = async (user) => await _witchMagic.UseSkill(user);
			ItemData fortuneTellerFTSkill = ItemDatabase.Instance.GetItem("fortune_teller_ft_skill");
			fortuneTellerFTSkill.OnUseAction = async (user) => await _fortuneTellerFT.UseSkill(user);

			_ = _bgmManager?.PlayBgm(0.0f, BGMList);

			PlayerManager.GrantInitialItems(_hotbarManager, GrantItemDic);

			List<string> myHaveSkills = RoleInfo.RoleSkillIds[_roleManager?.MyRole ?? 0];
			ushort myHaveSkillsCount = (ushort)myHaveSkills.Count;
			for (ushort i = 0; i < myHaveSkillsCount; i++)
			{
				GrantSkillItems.GrantInitialSkillItems(_hotbarManager, myHaveSkills[i]);
			}

			if (_uiController != null)
			{
				await _uiController.ShowRoleRevealAsync(_roleManager?.MyRole ?? 0, _roleManager?.MyFaction ?? 0, 5000);
				PlayerSpawner.SetPlayerPhysicsEnabled(_playerHandler.MyPlayerInstance, true);
			}

			GameOverUI.RegisterFactionColorFromHex(0u, ColorHex.ColorHexDic["§a"]);
			GameOverUI.RegisterFactionColorFromHex(1u, ColorHex.ColorHexDic["§4"]);

			await CustomModLogic.RunCustomModLogic(CustomModLogicAsyncs);
		}

		public override void _UnhandledInput(InputEvent @event)
		{
			bool isMenuOpen = _menuManager != null && _menuManager.IsMenuOpen;
			bool isChatFocused = _mainGameSceneChat?.IsChatInputFocused ?? false;

			if (!isMenuOpen && !isChatFocused && @event is InputEventKey keyEvent && keyEvent.Pressed && !keyEvent.Echo)
			{
				if (keyEvent.Keycode == Key.T && _mainGameSceneChat != null)
				{
					GD.Print($"[MainGameScene] T押下: isMenuOpen={isMenuOpen}, isChatFocused={isChatFocused}, _chatUI={_chatUI?.GetPath()}");
					_mainGameSceneChat.ToggleChatExpanded();
					bool expanded = _mainGameSceneChat.IsChatExpanded;
					Input.MouseMode = expanded ? Input.MouseModeEnum.Visible : Input.MouseModeEnum.Captured;
					_playerHandler?.MyPlayerInstance?.Call("set_movement_enabled", !expanded);
					GetViewport().SetInputAsHandled();
					return;
				}
			}

			if (_mainGameSceneChat?.ChatHandler != null && _mainGameSceneChat.ChatHandler.TryHandleUnhandledInput(@event, isMenuOpen))
			{
				return;
			}

			if (@event.IsActionPressed("ui_cancel") && !_chatUI.IsChatExpanded)
			{
				if (_menuManager != null && _menuManager.IsLocked)
				{
					return;
				}

				GD.Print("🔑 [MainGameScene] _UnhandledInput で ESCキー（ui_cancel）を検知しました。");
				_menuManager?.ToggleMenu();
				GetViewport().SetInputAsHandled();
			}
		}

		public override void _Input(InputEvent @event)
		{
			if (_mainGameSceneChat.IsChatInputFocused)
			{
				return;
			}

			if (_menuManager != null && _menuManager.IsMenuOpen)
			{
				return;
			}

			_combatHandler?.HandleInput(@event);
		}

		public override void _Process(double delta)
		{
			try
			{
				_connection?.Poll();
			}
			catch (Exception ex)
			{
				GD.PrintErr($"⚠️ [Realtime] Poll 例外: {ex.Message}");
			}

			_ = _uiHandler?.UpdateCoordsUI();
			_ = _uiHandler?.UpdateHpUIFromPlayer();
			_ = _uiHandler?.UpdateHungerUIFromPlayer();

			_playerTransformSyncHandler?.ProcessMovementSync();
			UpdateCurrentChunkBlockBiomes();
		}

		private void LoadUsernamesFromLobbyManager()
		{
			
			if (_lobbyManagerNode != null && _lobbyManagerNode.HasMethod("get_remote_player_usernames"))
			{
				Godot.Collections.Dictionary usernamesDict = _lobbyManagerNode.Call("get_remote_player_usernames").AsGodotDictionary();
				foreach (KeyValuePair<Variant, Variant> kvp in usernamesDict)
				{
					string playerId = kvp.Key.ToString();
					string username = kvp.Value.ToString();
					Usernames[playerId] = username;
					GD.Print($"📋 [MainGameScene] ユーザー名をロードしました: ID={playerId}, Name={username}");
				}
			}
			else
			{
				GD.Print("⚠️ [MainGameScene] LobbyManager が見つからないか、メソッドが存在しません。");
			}
		}

		public void UpdateCurrentChunkBlockBiomes()
		{
			if (_chunkManagerCpp != null && IsInstanceValid(_chunkManagerCpp) && _chunkManagerCpp.HasMethod("get_current_chunk_block_biomes"))
			{
				CurrentChunkBlockBiomes = _chunkManagerCpp.Call("get_current_chunk_block_biomes").AsGodotDictionary();
			}
			else
			{
				CurrentChunkBlockBiomes = [];
			}
		}

		public string GetBiomeAt(Vector3 targetPos)
		{
			UpdateCurrentChunkBlockBiomes();

			if (CurrentChunkBlockBiomes.TryGetValue(targetPos, out Variant biomeVal))
			{
				return biomeVal.ToString();
			}

			return string.Empty;
		}

		public static string GetMyUserId()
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
			SetProcess(false);

			GD.Print("🚪 [MainGameScene] _ExitTree: シーン破棄のため通信とBGMを安全に停止します。");
			_bgmManager?.StopBgm();
			_playerManager?.RemovePlayerManager();

			_mainGameSceneChat.DisposeChatHandler();

			if (_connection != null && _networkHandler != null)
			{
				_networkHandler.UnregisterEvents(_connection);
			}

			try
			{
				_connection?.Close();
			}
			catch (Exception ex)
			{
				GD.PrintErr($"⚠️ [MainGameScene] 通信切断エラー (無視): {ex.Message}");
			}

			base._ExitTree();
		}

		public void StopBGM() => _bgmManager?.StopBgm();
		public void SetRemotePlayerHp(int currentHp) => _remotePlayerManager?.SetMyHp(currentHp);
	}
}