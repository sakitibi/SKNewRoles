using Godot;
using System;
using System.Threading.Tasks;
using SKNewRoles2.SessionManagerSystem;

namespace SKNewRoles2.Game.Network
{
    internal sealed class RealtimeChannelJoiner(RealtimeEventHub eventHub)
    {
        private int _refCounter = 1;
        public async Task<bool> ConnectAndJoinAsync(
            GodotObject cppConnection,
            Func<bool> getJoined,
            Action<bool> setJoined,
            Func<bool> isDisposed,
            Func<bool> isCanceled,
            Action<string, Action<string, bool>> drainPackets,
            Action<string, bool> logState)
        {
            if (string.IsNullOrEmpty(SessionManager.SupabaseUrl) || string.IsNullOrEmpty(SessionManager.SupabaseAnonKey))
            {
                GD.PrintErr("❌ [Realtime] Supabase の設定が不足しています。");
                logState("EnsureConnected_MissingConfig", true);
                return false;
            }

            string wsUrl = $"{SessionManager.SupabaseUrl.Replace("https://", "wss://")}/realtime/v1/websocket?apikey={SessionManager.SupabaseAnonKey}";
            Error err = (Error)cppConnection.Call("connect_to_url", wsUrl).AsInt32();

            if (err != Error.Ok)
            {
                GD.PrintErr($"❌ [Realtime] 接続初期化失敗: {err}");
                logState($"EnsureConnected_ConnectFailed({err})", true);
                return false;
            }

            setJoined(false);
            logState("EnsureConnected_Start", true);
            GD.Print("🌐 [Realtime] WebSocket 接続を開始しました。");

            int timeoutCounter = 0;
            while (timeoutCounter < 100)
            {
                if (isDisposed() || isCanceled())
                {
                    logState("EnsureConnected_Canceled", true);
                    return false;
                }

                cppConnection.Call("poll");
                logState("EnsureConnected_Poll", false);

                long state = cppConnection.Call("get_ready_state").AsInt64();

                if (state == (long)WebSocketPeer.State.Open)
                {
                    if (!getJoined() && timeoutCounter % 10 == 0)
                    {
                        string topicName = RealtimeTopicProvider.GetCurrentTopic();
                        GD.Print($"📤 [Realtime] チャンネル参加リクエスト送信: {topicName}");
                        cppConnection.Call("send_join_channel", topicName, _refCounter++.ToString());
                    }

                    drainPackets("EnsureConnected", (message, _) =>
                    {
                        GD.Print($"📥 [EnsureConnected] 受信: {message}");
                        bool nextJoined = eventHub.DispatchAndRoute(message, getJoined());
                        setJoined(nextJoined);
                    });

                    if (getJoined())
                    {
                        logState("EnsureConnected_Joined", true);
                        GD.Print("✅ [Realtime] チャンネル参加完了！");
                        return true;
                    }
                }
                else if (state == (long)WebSocketPeer.State.Closed)
                {
                    GD.PrintErr("❌ [Realtime] 接続が切断されました。");
                    logState("EnsureConnected_Closed", true);
                    return false;
                }

                await Task.Delay(100);
                timeoutCounter++;
            }

            GD.PrintErr("⚠️ [Realtime] 接続待機タイムアウト。");
            logState("EnsureConnected_Timeout", true);
            return false;
        }
    }
}