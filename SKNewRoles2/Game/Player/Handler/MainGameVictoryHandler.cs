using Godot;
using System.Collections.Generic;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;
using SKNewRoles2.Game.UI;
using SKNewRoles2.Game.Role;

namespace SKNewRoles2.Game.Player.Handler
{
    public class MainGameVictoryHandler(MainGameScene scene, RealtimeConnection connection, GameMenuManager gameMenuManager, MainGamePlayerHandler playerHandler)
    {
        private Node _victoryManager;
        private CanvasLayer _hudManager;
        private bool _isGameOverShown = false;

        public void Initialize()
        {
            _victoryManager = scene.GetNode<Node>("VictoryManager");
            _hudManager = scene.GetNode<CanvasLayer>("HUDManager");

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

            gameMenuManager?.DestroyMenu();
            if (gameMenuManager != null) gameMenuManager?.IsLocked = true;

            _hudManager.QueueFree();

            GD.Print($"🏆 [MainGameVictoryHandler] ゲーム終了画面を表示します。勝者陣営 ID: {winningFaction}");

            if (scene.Usernames != null)
            {
                GD.Print($"📋 [ShowGameOverUI] scene.Usernames の登録数: {scene.Usernames.Count}");
                foreach (KeyValuePair<string, string> kvp in scene.Usernames)
                {
                    GD.Print($"   -> Usernames ID: {kvp.Key}, Name: {kvp.Value}");
                }
            }
            else
            {
                GD.PrintErr("❌ [ShowGameOverUI] scene.Usernames が null です！");
            }

            Godot.Collections.Dictionary rawDict = [];
            if (_victoryManager != null && _victoryManager.HasMethod("get_all_players_status"))
            {
                rawDict = _victoryManager.Call("get_all_players_status").AsGodotDictionary();
                GD.Print($"📦 [ShowGameOverUI] VictoryManager rawDict の登録数: {rawDict.Count}");
            }
            else
            {
                GD.PrintErr("❌ [ShowGameOverUI] _victoryManager が null または get_all_players_status がありません。");
            }

            Dictionary<string, PlayerStatusInfo> playersStatusMap = [];

            if (scene.Usernames != null && scene.Usernames.Count > 0)
            {
                foreach (KeyValuePair<string, string> kvp in scene.Usernames)
                {
                    string playerId = kvp.Key;
                    string displayName = kvp.Value;

                    if (playerId == MainGameScene.GetMyUserId() && (string.IsNullOrEmpty(displayName) || displayName == playerId))
                    {
                        displayName = SessionManager.Instance?.CurrentSession?.User?.UserName 
                            ?? SessionManager.Instance?.CurrentSession?.User?.Email 
                            ?? playerId;
                    }

                    uint role = 0;
                    uint faction = 0;
                    bool isAlive = true;

                    if (rawDict.ContainsKey(playerId) && rawDict[playerId].AsGodotDictionary() is Godot.Collections.Dictionary pData)
                    {
                        role = pData.ContainsKey("role") ? pData["role"].AsUInt32() : 0U;
                        faction = pData.ContainsKey("faction") ? pData["faction"].AsUInt32() : 0U;
                        isAlive = pData.ContainsKey("is_alive") && pData["is_alive"].AsBool();
                    }

                    playersStatusMap[playerId] = new()
                    {
                        PlayerName = displayName,
                        Role = role,
                        Faction = faction,
                        IsAlive = isAlive
                    };
                    GD.Print($"🔍 [ShowGameOverUI] rawDict keys: {string.Join(", ", rawDict.Keys)}");
                    if (rawDict.ContainsKey(playerId))
                    {
                        GD.Print($"   rawDict[{playerId}] = {rawDict[playerId]}");
                    }
                    GD.Print($"➕ [ShowGameOverUI] リザルト追加: ID={playerId}, Name={displayName}, Role={role}, Faction={faction}, Alive={isAlive}");
                }
            }
            else
            {
                foreach (Variant key in rawDict.Keys)
                {
                    string playerId = key.AsString();
                    Godot.Collections.Dictionary pData = rawDict[key].AsGodotDictionary();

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
                    GD.Print($"➕ [ShowGameOverUI(Fallback)] リザルト追加: ID={playerId}, Name={displayName}");
                }
            }

            GD.Print($"🖥️ [ShowGameOverUI] UIController へ画面表示を指示します (プレイヤー数: {playersStatusMap.Count}件)");

            if (playerHandler.MyPlayerInstance != null)
            {
                playerHandler.MyPlayerInstance?.Call("set_movement_enabled", false);
            }
            else
            {
                GD.PrintErr("エラー: MyPlayerInstanceがnullです!");
            }
            
            if (scene.UIController != null)
            {
                scene.UIController.ShowGameOverScreen(winningFaction, playersStatusMap);
                GD.Print("✅ [ShowGameOverUI] ShowGameOverScreen 呼び出し完了。");
            }
            else
            {
                GD.PrintErr("❌ [ShowGameOverUI] scene.UIController が null です！");
            }
        }
    }
}