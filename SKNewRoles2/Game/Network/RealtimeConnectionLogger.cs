using Godot;

namespace SKNewRoles2.Game.Network
{
    internal sealed class RealtimeConnectionLogger
    {
        private readonly double _heartbeatIntervalSec;
        private string _lastLog = "";
        private double _heartbeatTimer = 0.0;

        public RealtimeConnectionLogger(double heartbeatIntervalSec = 3.0)
        {
            _heartbeatIntervalSec = heartbeatIntervalSec;
        }

        public void LogState(
            GodotObject cppConnection,
            bool isJoinedChannel,
            bool disposed,
            bool ctsCanceled,
            string source = "",
            bool force = false)
        {
            string summary = BuildSummary(cppConnection, isJoinedChannel, disposed, ctsCanceled);
            string full = string.IsNullOrEmpty(source) ? summary : $"{summary} | From={source}";

            if (!force && full == _lastLog) return;

            _lastLog = full;
            GD.Print($"🔌 [CONN] {full}");
        }

        public void TickHeartbeat(
            GodotObject cppConnection,
            bool isJoinedChannel,
            bool disposed,
            bool ctsCanceled,
            double delta)
        {
            _heartbeatTimer += delta > 0.0 ? delta : GetProcessDeltaFallback();
            if (_heartbeatTimer < _heartbeatIntervalSec) return;

            _heartbeatTimer = 0.0;
            LogState(cppConnection, isJoinedChannel, disposed, ctsCanceled, "Heartbeat", force: true);
        }

        private static string BuildSummary(
            GodotObject cppConnection,
            bool isJoinedChannel,
            bool disposed,
            bool ctsCanceled)
        {
            if (disposed)
            {
                return "STATE=Disposed | Joined=false";
            }

            if (cppConnection == null)
            {
                return "STATE=CppNull | Joined=false";
            }

            WebSocketPeer.State wsState = (WebSocketPeer.State)cppConnection.Call("get_ready_state").AsInt64();
            string topic = RealtimeTopicProvider.GetCurrentTopic();

            return $"STATE={wsState} | Joined={isJoinedChannel} | Topic={topic} | CtsCanceled={ctsCanceled}";
        }

        private static double GetProcessDeltaFallback()
        {
            SceneTree tree = Engine.GetMainLoop() as SceneTree;
            return tree?.Root?.GetProcessDeltaTime() ?? 0.016;
        }
    }
}