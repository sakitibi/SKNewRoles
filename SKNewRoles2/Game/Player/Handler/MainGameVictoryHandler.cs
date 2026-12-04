using Godot;
using System.Collections.Generic;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;
using SKNewRoles2.Game.UI;
using System.Linq;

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

                if (scene.Usernames != null)
                {
                    foreach (KeyValuePair<string, string> kvp in scene.Usernames)
                    {
                        string playerId = kvp.Key;
                        Godot.Collections.Dictionary rawDict = _victoryManager.HasMethod("get_all_players_status") 
                            ? _victoryManager.Call("get_all_players_status").AsGodotDictionary() 
                            : [];

                        if (!rawDict.ContainsKey(playerId))
                        {
                            _victoryManager.Call("update_player_status", playerId, 0, 0, true);
                            GD.Print($"[MainGameVictoryHandler] プレイヤーを VictoryManager に初期登録しました: {playerId} ({kvp.Value})");
                        }
                    }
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
            GD.Print($"[MainGameVictoryHandler] 自分のプレイヤーの死亡を検知しました: {playerId}");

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

            Godot.Collections.Dictionary rawDict = [];
            if (_victoryManager != null && _victoryManager.HasMethod("get_all_players_status"))
            {
                rawDict = _victoryManager.Call("get_all_players_status").AsGodotDictionary();
            }

            Dictionary<string, PlayerStatusInfo> playersStatusMap = [];

            if (scene.Usernames != null)
            {
                Godot.Collections.Dictionary allStatuses = [];
                foreach (KeyValuePair<string, string> kvp in scene.Usernames)
                {
                    string playerId = kvp.Key;
                    Godot.Collections.Dictionary pData = new()
                    {
                        { "role", (uint)0 },
                        { "faction", (uint)0 },
                        { "is_alive", true }
                    };
                    allStatuses.Add(playerId, pData);
                }

                if (_victoryManager.HasMethod("set_all_players_status"))
                {
                    _victoryManager.Call("set_all_players_status", allStatuses);
                    GD.Print($"[MainGameVictoryHandler] VictoryManager に全プレイヤーのステータスを一括登録しました（総数: {scene.Usernames.Count}件）");
                }
                else
                {
                    foreach (KeyValuePair<string, string> kvp in scene.Usernames)
                    {
                        string playerId = kvp.Key;
                        _victoryManager.Call("update_player_status", playerId, 0, 0, true);
                        GD.Print($"[MainGameVictoryHandler] プレイヤーを個別に初期登録しました: {playerId} ({kvp.Value})");
                    }
                }
            }
            else
            {
                List<string> dictKeys = [.. rawDict.Keys.Select(v => v.ToString())];
                
                for (int i = 0; i < dictKeys.Count; i++)
                {
                    string playerId = dictKeys[i];
                    Godot.Collections.Dictionary pData = rawDict[playerId].AsGodotDictionary();

                    string displayName = playerId;
                    if (playerId == MainGameScene.GetMyUserId())
                    {
                        displayName = SessionManager.Instance?.CurrentSession?.User?.UserName 
                                    ?? SessionManager.Instance?.CurrentSession?.User?.Email 
                                    ?? playerId;
                    }

                    playersStatusMap[playerId] = new()
                    {
                        PlayerName = displayName,
                        Role = pData.ContainsKey("role") ? pData["role"].AsUInt32() : 0U,
                        Faction = pData.ContainsKey("faction") ? pData["faction"].AsUInt32() : 0U,
                        IsAlive = pData.ContainsKey("is_alive") && pData["is_alive"].AsBool()
                    };
                }
            }

            scene.UIController?.ShowGameOverScreen(winningFaction, playersStatusMap);
            gameMenuManager?.DestroyMenu();
        }
    }
}