using Godot;
using SKNewRoles2.SessionManagerSystem;
using SKNewRoles2.Game.Network;

namespace SKNewRoles2.Game.Player.Handler
{
    public class MainGameVictoryHandler(MainGameScene scene, RealtimeConnection connection)
    {
        private Node _victoryManager;

        public void Initialize()
        {
            _victoryManager = scene.GetNode<Node>("VictoryManager");
            if (_victoryManager != null)
            {
                connection.VictoryManagerNode = _victoryManager;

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

            // サーバー(ホスト)からのゲーム終了通知を受信したときの処理
            connection.OnGameOverReceived += (winningFaction) =>
            {
                GD.Print($"[MainGameVictoryHandler] サーバー(ホスト)からゲーム終了通知を受信しました (勝者陣営: {winningFaction})");
                ShowGameOverUI((int)winningFaction);
            };
        }

        public void HandleMyPlayerDied(string playerId, uint role, uint faction)
        {
            GD.Print($"[MainGameVictoryHandler] 自分のプレイヤーの死亡を検知しました: {playerId}");

            if (_victoryManager != null)
            {
                _victoryManager.Call("set_player_dead", playerId);
                _victoryManager.Call("update_player_status", playerId, role, faction, false);
            }
            else
            {
                GD.PrintErr("⚠️ [MainGameVictoryHandler] VictoryManager ノードが見つかりません。");
            }
        }

        private void ShowGameOverUI(int winningFaction)
        {
            GD.Print($"🏆 [MainGameVictoryHandler] ゲーム終了画面を表示します。勝者陣営 ID: {winningFaction}");
            // TODO: UIController を通じた勝利画面の表示処理など
            // _scene.UIController?.ShowVictoryScreen(winningFaction);
        }
    }
}