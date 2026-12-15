using Godot;
using System;
using System.Collections.Generic;
using System.Threading;
using System.Threading.Tasks;

namespace SKNewRoles2.Game.Network
{
    public class RealtimeConnection : IDisposable
    {
        private readonly GodotObject _cppConnection;
        private readonly RealtimeEventHub _eventHub = new();
        private readonly RealtimeConnectionLogger _logger = new(heartbeatIntervalSec: 3.0);
        private readonly RealtimeChannelJoiner _channelJoiner;
        private CancellationTokenSource _cts = new();
        private bool _disposed = false;

        public WebSocketPeer Client => _cppConnection?.Call("get_client").As<WebSocketPeer>();
        public GodotObject CppObject => _cppConnection;

        public bool IsJoinedChannel
        {
            get => _cppConnection != null && _cppConnection.Call("is_joined_channel").AsBool();
            private set
            {
                if (_cppConnection != null)
                {
                    _cppConnection.Call("set_joined_channel", value);
                    LogConnectionState("SetJoinedChannel");
                }
            }
        }

        public int PingMs { get; private set; } = -1;

        public Node VictoryManagerNode
        {
            get => _eventHub.VictoryManagerNode;
            set => _eventHub.VictoryManagerNode = value;
        }

        public event Action<string, string, uint> OnAttackReceived
        {
            add => _eventHub.OnAttackReceived += value;
            remove => _eventHub.OnAttackReceived -= value;
        }

        public event Action<string, float, float, float, float, float, float> OnTransformReceived
        {
            add => _eventHub.OnTransformReceived += value;
            remove => _eventHub.OnTransformReceived -= value;
        }

        public event Action<string, int, int> OnHpReceived
        {
            add => _eventHub.OnHpReceived += value;
            remove => _eventHub.OnHpReceived -= value;
        }

        public event Action<string, int, int> OnHungerReceived
        {
            add => _eventHub.OnHungerReceived += value;
            remove => _eventHub.OnHungerReceived -= value;
        }

        public event Action<string, int> OnHotbarSlotReceived
        {
            add => _eventHub.OnHotbarSlotReceived += value;
            remove => _eventHub.OnHotbarSlotReceived -= value;
        }

        public event Action<string, int, string, int> OnHotbarItemReceived
        {
            add => _eventHub.OnHotbarItemReceived += value;
            remove => _eventHub.OnHotbarItemReceived -= value;
        }

        public event Action<string, uint, uint> OnRoleAssignedReceived
        {
            add => _eventHub.OnRoleAssignedReceived += value;
            remove => _eventHub.OnRoleAssignedReceived -= value;
        }

        public event Action<string, Dictionary<string, string>> OnSkinReceived
        {
            add => _eventHub.OnSkinReceived += value;
            remove => _eventHub.OnSkinReceived -= value;
        }

        public event Action<string> OnPlayerLeaveReceived
        {
            add => _eventHub.OnPlayerLeaveReceived += value;
            remove => _eventHub.OnPlayerLeaveReceived -= value;
        }

        public event Action<int> OnGameOverReceived
        {
            add => _eventHub.OnGameOverReceived += value;
            remove => _eventHub.OnGameOverReceived -= value;
        }

        public event Action<string> OnPlayerInitCompleteReceived
        {
            add => _eventHub.OnPlayerInitCompleteReceived += value;
            remove => _eventHub.OnPlayerInitCompleteReceived -= value;
        }
        
        public event Action<string, string, string, string> OnChatMessageReceived
        {
            add => _eventHub.OnChatMessageReceived += value;
            remove => _eventHub.OnChatMessageReceived -= value;
        }

        public RealtimeConnection()
        {
            _channelJoiner = new(_eventHub);

            try
            {
                _cppConnection = (GodotObject)ClassDB.Instantiate("RealtimeConnection");
                if (_cppConnection == null)
                {
                    GD.PrintErr("❌ [RealtimeConnection] C++製 RealtimeConnection のインスタンス化に失敗しました。");
                }
                LogConnectionState("Ctor", force: true);
            }
            catch (Exception ex)
            {
                GD.PrintErr($"❌ [RealtimeConnection] 例外発生: {ex.Message}");
            }
        }

        public void LogConnectionState(string source = "", bool force = false)
        {
            _logger.LogState(
                _cppConnection,
                IsJoinedChannel,
                _disposed,
                _cts?.IsCancellationRequested ?? true,
                source,
                force);
        }

        public async Task<bool> EnsureConnectedAsync()
        {
            if (_cppConnection == null)
            {
                LogConnectionState("EnsureConnected_CppNull", force: true);
                return false;
            }

            if (_disposed)
            {
                LogConnectionState("EnsureConnected_Disposed", force: true);
                return false;
            }

            if (_cts.IsCancellationRequested)
            {
                _cts.Dispose();
                _cts = new CancellationTokenSource();
            }

            long currentState = _cppConnection.Call("get_ready_state").AsInt64();
            if (currentState == (long)WebSocketPeer.State.Open && IsJoinedChannel)
            {
                LogConnectionState("EnsureConnected_AlreadyReady");
                return true;
            }

            return await _channelJoiner.ConnectAndJoinAsync(
                _cppConnection,
                () => IsJoinedChannel,
                joined => IsJoinedChannel = joined,
                () => _disposed,
                () => _cts?.IsCancellationRequested ?? true,
                DrainPackets,
                LogConnectionState);
        }

        public void Poll(double delta = 0.0)
        {
            if (_cppConnection == null || _disposed)
            {
                LogConnectionState("Poll_Invalid");
                return;
            }

            _cppConnection.Call("poll");
            LogConnectionState("Poll");

            _logger.TickHeartbeat(
                _cppConnection,
                IsJoinedChannel,
                _disposed,
                _cts?.IsCancellationRequested ?? true,
                delta);

            long state = _cppConnection.Call("get_ready_state").AsInt64();
            if (state != (long)WebSocketPeer.State.Open) return;

            DrainPackets(null, (message, _) =>
            {
                IsJoinedChannel = _eventHub.DispatchAndRoute(message, IsJoinedChannel);
            });
        }

        private void DrainPackets(string _, Action<string, bool> onMessage)
        {
            if (_cppConnection == null) return;

            long packetCount = _cppConnection.Call("get_available_packet_count").AsInt64();
            while (packetCount > 0)
            {
                string message = _cppConnection.Call("get_next_packet_string").AsString();
                if (!string.IsNullOrEmpty(message))
                {
                    onMessage?.Invoke(message, IsJoinedChannel);
                }
                packetCount = _cppConnection.Call("get_available_packet_count").AsInt64();
            }
        }

        public void Close()
        {
            if (_disposed) return;
            try
            {
                _cts?.Cancel();
                Client?.Close(1000, "Scene exit");
            }
            catch (Exception ex)
            {
                GD.PrintErr($"⚠️ [Realtime] Close 例外: {ex.Message}");
            }
            finally
            {
                IsJoinedChannel = false;
                LogConnectionState("Close", force: true);
            }
        }

        public void Dispose()
        {
            if (_disposed) return;
            Close();
            _cts?.Dispose();
            _disposed = true;
            LogConnectionState("Dispose", force: true);
            GC.SuppressFinalize(this);
        }
    }
}