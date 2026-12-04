using Godot;
using System.Collections.Generic;
using SKNewRoles2.Lobby.JOIN.Services.Realtime;
using SKNewRoles2.SessionManagerSystem;
using System.Threading.Tasks;

namespace SKNewRoles2.Lobby
{
    public partial class LobbyBridge : Node
    {
        [Export] private Node3D _lobbyRoom3D;
        private LobbyBridge _cppLobbyManager;
        private float _broadcastTimer = 0.0f;
        private const float BroadcastInterval = 0.1f;
        private float _usernameBroadcastTimer = 0.0f;

        public override async void _Ready()
        {
            // 既存の取得処理
            _cppLobbyManager = _lobbyRoom3D.GetNode<LobbyBridge>("LobbyManager");

            // イベントの購読登録
            RealtimeEvents.OnPlayerTransformReceivedAll += OnPlayerTransformReceivedAll;
            RealtimeEvents.OnPlayerSkinReceived += OnPlayerSkinReceived;
            RealtimeEvents.OnPlayerUsernameReceived += OnPlayerUsernameReceived;
            RealtimeEvents.OnPlayerLeaveReceived += OnPlayerLeaveReceived;
            
            GD.Print("🌁 LobbyBridge: C++へのフル3Dトランスフォーム・スキン仲介システムが正常に起動しました。");

            await RealtimeConnectionService.EnsureConnectedAsync(5000);
            SendMySkin();
            
            await Task.Delay(1000);
            SendMyUsername();
        }

        public override void _ExitTree()
        {
            // イベントの解除
            RealtimeEvents.OnPlayerTransformReceivedAll -= OnPlayerTransformReceivedAll;
            RealtimeEvents.OnPlayerSkinReceived -= OnPlayerSkinReceived;
            RealtimeEvents.OnPlayerUsernameReceived -= OnPlayerUsernameReceived;
            RealtimeEvents.OnPlayerLeaveReceived -= OnPlayerLeaveReceived;
        }

        private static void SendMyUsername()
        {
            string username = SessionManager.Instance?.CurrentSession?.User?.UserName;
            if (string.IsNullOrEmpty(username))
            {
                username = SessionManager.Instance?.CurrentSession?.User?.Email ?? "Guest";
            }
            _ = RealtimeLobbySender.LobbySendUsernameBroadcast(username);
        }

        private void OnPlayerUsernameReceived(string playerId, string username)
        {
            GD.Print($"👤 [受信デバッグ] ユーザー名パケット受信: PlayerID={playerId}, Name={username}");
            
            if (_cppLobbyManager != null && IsInstanceValid(_cppLobbyManager))
            {
                if (_cppLobbyManager.HasMethod("update_remote_player_username"))
                {
                    _cppLobbyManager.Call("update_remote_player_username", playerId, username);
                    GD.Print($"✅ [受信デバッグ] C++側へのユーザー名登録成功: {playerId} -> {username}");
                }
                else
                {
                    GD.PrintErr($"❌ [受信デバッグ] C++側で update_remote_player_username メソッドが見つかりません！");
                }
            }
            else
            {
                GD.PrintErr($"❌ [受信デバッグ] _cppLobbyManager が null または無効です。");
            }
        }

        private void OnPlayerLeaveReceived(string playerId)
        {
            if (_cppLobbyManager != null && IsInstanceValid(_cppLobbyManager))
            {
                if (_cppLobbyManager.HasMethod("remove_remote_player"))
                {
                    _cppLobbyManager.Call("remove_remote_player", playerId);
                    GD.Print($"👋 [LobbyBridge] C++側へリモートプレイヤー ({playerId}) の削除を要求しました。");
                }
            }
        }

        private void SendMySkin()
        {
            if (_cppLobbyManager is LobbyBridge lobbyNode3D)
            {
                Node3D myPlayer = lobbyNode3D.GetNodeOrNull<Node3D>("MyPlayer");
                if (myPlayer != null && IsInstanceValid(myPlayer))
                {
                    Dictionary<string, string> mySkins = LobbySkinManager.ApplySavedSkinAndGetPresets(myPlayer);
                    _ = RealtimeLobbySender.LobbySendSkinBroadcast(mySkins);
                }
                else
                {
                    Dictionary<string, string> defaultSkins = LobbySkinManager.ApplySavedSkinAndGetPresets(new Node3D());
                    _ = RealtimeLobbySender.LobbySendSkinBroadcast(defaultSkins);
                }
            }
        }

        public override void _Process(double delta)
        {
            RealtimeLobbyReceiver.PollRealtimeEvents();

            _usernameBroadcastTimer += (float)delta;
            if (_usernameBroadcastTimer >= 5.0f)
            {
                _usernameBroadcastTimer = 0.0f;
                SendMyUsername();
            }

            if (_cppLobbyManager is LobbyBridge lobbyNode3D)
            {
                Node3D myPlayer = lobbyNode3D.GetNodeOrNull<Node3D>("MyPlayer");
                if (myPlayer != null && IsInstanceValid(myPlayer))
                {
                    LobbyRealtimeHelper.UpdatePlayerTransformBroadcast(
                        myPlayer, 
                        ref _broadcastTimer, 
                        (float)delta, 
                        BroadcastInterval
                    );
                }
            }
        }

        private void OnPlayerTransformReceivedAll(string playerId, float px, float py, float pz, float rx, float ry, float rz)
        {
            if (_cppLobbyManager != null && IsInstanceValid(_cppLobbyManager))
            {
                if (_cppLobbyManager.HasMethod("update_remote_player_transform"))
                {
                    _cppLobbyManager.Call("update_remote_player_transform", playerId, px, py, pz, rx, ry, rz);
                }
            }
        }

        private void OnPlayerSkinReceived(string playerId, Dictionary<string, string> skinPresets)
        {
            if (_cppLobbyManager != null && IsInstanceValid(_cppLobbyManager))
            {
                if (_cppLobbyManager.HasMethod("update_remote_player_skin"))
                {
                    var godotDict = new Godot.Collections.Dictionary<string, string>();
                    foreach (KeyValuePair<string, string> kvp in skinPresets)
                    {
                        godotDict[kvp.Key] = kvp.Value;
                    }

                    _cppLobbyManager.Call("update_remote_player_skin", playerId, godotDict);
                    GD.Print($"🎨 [LobbyBridge] C++側へリモートプレイヤー ({playerId}) のスキン適用を要求しました。");
                }
            }
        }
    }
}