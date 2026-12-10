using System;
using System.Diagnostics;
using System.Threading.Tasks;
using Godot;
using SKNewRoles2.Game.Role;
using SKNewRoles2.Game.Network;
using SKNewRoles2.Game.Player;
using SKNewRoles2.SessionManagerSystem;

namespace SKNewRoles2.Game
{
    public class GameInitializer
    {
        public static async Task InitializeAsync(
            MainGameScene scene,
            RealtimeConnection connection,
            GameRoleManager roleManager,
            GameRoleState roleState,
            RemotePlayerManager remotePlayerManager,
            PackedScene opponentScene,
            Node3D chunkManager,
            GameUIController uiController,
            PlayerSpawner playerSpawner,
            PlayerManager playerManager
        )
        {
            Stopwatch totalSw = Stopwatch.StartNew();
            Stopwatch stepSw = new();

            try
            {
                if (connection == null) GD.PrintErr("❌ [GameInitializer] 引数 'connection' が null です！");
                if (roleManager == null) GD.PrintErr("❌ [GameInitializer] 引数 'roleManager' が null です！");
                if (remotePlayerManager == null) GD.PrintErr("❌ [GameInitializer] 引数 'remotePlayerManager' が null です！");
                if (scene == null) GD.PrintErr("❌ [GameInitializer] 引数 'scene' が null です！");
                if (chunkManager == null) GD.PrintErr("❌ [GameInitializer] 引数 'chunkManager' が null です！");

                // WebSocket 接続 / チャンネル参加
                if (connection != null)
                {
                    stepSw.Restart();
                    bool isConnected = await connection.EnsureConnectedAsync();
                    stepSw.Stop();
                    GD.Print($"⏱️ [Perf][GameInitializer] 1. EnsureConnectedAsync: {stepSw.ElapsedMilliseconds} ms (connected={isConnected})");

                    if (!isConnected)
                    {
                        GD.PrintErr("❌ [Realtime] MainGameScene での WebSocket 接続に失敗しました。");
                    }
                }

                // RoleManager / PlayerManager 初期化
                stepSw.Restart();
                Node roleNode = scene?.GetNodeOrNull<Node>("RoleManager");
                if (roleNode == null)
                {
                    GD.PrintErr("⚠️ [GameInitializer] シーン内に 'RoleManager' ノードが見つかりません。");
                }

                roleManager?.Initialize(roleNode, connection);
                playerManager?.InitializePlayerManager();
                stepSw.Stop();
                GD.Print($"⏱️ [Perf][GameInitializer] 2. Role & PlayerManager 初期化: {stepSw.ElapsedMilliseconds} ms");

                string myUserId = MainGameScene.GetMyUserId();
                if (string.IsNullOrEmpty(myUserId))
                {
                    GD.PrintErr("⚠️ [GameInitializer] myUserId が取得できなかったか、空です。");
                }

                // RemotePlayerManager 初期化
                if (remotePlayerManager != null)
                {
                    stepSw.Restart();
                    await remotePlayerManager.Initialize(opponentScene, myUserId, connection, scene, playerSpawner);
                    stepSw.Stop();
                    GD.Print($"⏱️ [Perf][GameInitializer] 3. RemotePlayerManager.Initialize: {stepSw.ElapsedMilliseconds} ms");
                }

                // 初期チャンク読み込み待機
                if (chunkManager != null)
                {
                    stepSw.Restart();
                    await ChunkLoader.WaitForInitialChunksLoadedAsync(chunkManager);
                    stepSw.Stop();
                    GD.Print($"⏱️ [Perf][GameInitializer] 4. WaitForInitialChunksLoadedAsync: {stepSw.ElapsedMilliseconds} ms");
                }
                else
                {
                    GD.PrintErr("⚠️ [GameInitializer] chunkManager が null のためチャンク待機をスキップします。");
                }

                // ホスト側の役職割り当て・送信
                bool isHost = SessionManager.Instance != null && SessionManager.Instance.IsHost;
                if (isHost)
                {
                    GD.Print("👑 [GameInitializer] ホストとして全員の役職割り当てを開始します。");
                    if (roleManager != null)
                    {
                        stepSw.Restart();
                        await roleManager.AssignRolesToAllPlayers(myUserId);
                        stepSw.Stop();
                        GD.Print($"⏱️ [Perf][GameInitializer] 5. AssignRolesToAllPlayers (Host): {stepSw.ElapsedMilliseconds} ms");
                    }
                }
                else
                {
                    GD.Print("⏳ [GameInitializer] ゲストとしてホストからの役職受信を待機します。");
                }

                // 役職受信待機
                if (roleManager != null)
                {
                    stepSw.Restart();
                    bool received = await roleManager.WaitForRoleAssignedAsync(timeoutMs: 1000000);
                    stepSw.Stop();
                    GD.Print($"⏱️ [Perf][GameInitializer] 6. WaitForRoleAssignedAsync: {stepSw.ElapsedMilliseconds} ms (received={received})");

                    if (!received)
                    {
                        GD.PrintErr("⚠️ [GameInitializer] 役職受信タイムアウトのため、デフォルト(生徒)を適用します。");
                        roleState.ApplyRole(0, 0);
                    }
                }
            }
            catch (Exception ex)
            {
                GD.PrintErr($"❌ [GameInitializer] 初期化待機中にエラーが発生しました: {ex.Message} \nStackTrace: {ex.StackTrace}");
            }
            finally
            {
                stepSw.Restart();
                uiController?.HideLoadingScene();
                stepSw.Stop();
                totalSw.Stop();
                GD.Print($"[Perf][GameInitializer] 7. HideLoadingScene: {stepSw.ElapsedMilliseconds} ms");
                GD.Print($"[Perf][GameInitializer] InitializeAsync 合計時間: {totalSw.ElapsedMilliseconds} ms");
            }
        }
    }
}