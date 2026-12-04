using Godot;
using System.Collections.Generic;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;
using SKNewRoles2.Game.UI;

namespace SKNewRoles2.Game.Player.Handler
{
    public class MainGameVictoryHandler(MainGameScene scene, RealtimeConnection connection, GameMenuManager gameMenuManager)
    {
        private Node _victoryManager;
        private bool _isGameOverShown = false;

        public void Initialize()
        {
            _victoryManager = scene.GetNodeOrNull<Node>("VictoryManager");
            if (_victoryManager != null)
            {
                bool isHost = SessionManager.Instance != null && SessionManager.Instance.IsHost;
                _victoryManager.Call("set_is_host", isHost);
                connection.VictoryManagerNode = _victoryManager;

                if (isHost)
                {
                    _victoryManager.Call("start_game");
                }

                _victoryManager.Connect("game_over", Callable.From<int>(async (winningFaction) =>
                {
                    GD.Print($"[MainGameVictoryHandler] VictoryManager から game_over シグナルを受信しました (勝者陣営: {winningFaction})");

                    if (SessionManager.Instance != null && SessionManager.Instance.IsHost)
                    {
                        GD.Print($"[MainGameVictoryHandler] ホストとしてゲーム終了をブロードキャストします...");
                        await RealtimeBroadcaster.SendGameOverAsync(connection, (uint)winningFaction);
                    }

                    ShowGameOverUI(winningFaction);
                }));
            }
            else
            {
                GD.PrintErr("⚠️ [MainGameVictoryHandler] VictoryManager ノードが見つかりません。");
            }

            connection.OnGameOverReceived += (winningFaction) =>
            {
                int factionId = winningFaction;
                GD.Print($"[MainGameVictoryHandler] サーバー(ホスト)からゲーム終了通知を受信しました (勝者陣営: {factionId})");
                ShowGameOverUI(factionId);
            };
        }

        public void HandleMyPlayerDied(string playerId, uint role, uint faction)
        {
            GD.Print($"[MainGameVictoryHandler] 自己的プレイヤーの死亡を検知しました: {playerId}");

            if (_victoryManager != null)
            {
                _victoryManager.Call("update_player_status", playerId, role, faction, false);
                _victoryManager.Call("set_player_dead", playerId);
            }
            else
            {
                GD.PrintErr("⚠️ [MainGameVictoryHandler] VictoryManager ノードが見つかりません。");
            }
        }

        private void ShowGameOverUI(int winningFaction)
        {
            if (_isGameOverShown) return;
            _isGameOverShown = true;

            GD.Print($"🏆 [MainGameVictoryHandler] ゲーム終了画面を表示します。勝者陣営 ID: {winningFaction}");

            Dictionary<string, PlayerStatusInfo> playersStatusMap = [];
            if (_victoryManager != null && _victoryManager.HasMethod("get_all_players_status"))
            {
                Godot.Collections.Dictionary rawDict = _victoryManager.Call("get_all_players_status").AsGodotDictionary();
                foreach (var key in rawDict.Keys)
                {
                    string playerId = key.AsString();
                    Godot.Collections.Dictionary pData = rawDict[key].AsGodotDictionary();

                    string displayName = playerId;
                    if (scene.Usernames != null && scene.Usernames.TryGetValue(playerId, out string name))
                    {
                        displayName = name;
                    }
                    else if (playerId == MainGameScene.GetMyUserId())
                    {
                        displayName = SessionManager.Instance?.CurrentSession?.User?.UserName 
                                    ?? SessionManager.Instance?.CurrentSession?.User?.Email 
                                    ?? playerId;
                    }

                    playersStatusMap[playerId] = new()
                    {
                        PlayerName = displayName,
                        Role = pData.ContainsKey("role") ? pData["role"].AsUInt32() : 0,
                        Faction = pData.ContainsKey("faction") ? pData["faction"].AsUInt32() : 0,
                        IsAlive = pData.ContainsKey("is_alive") && pData["is_alive"].AsBool()
                    };
                }
            }

            scene.UIController?.ShowGameOverScreen(winningFaction, playersStatusMap);
            gameMenuManager?.DestroyMenu();
        }
    }
}