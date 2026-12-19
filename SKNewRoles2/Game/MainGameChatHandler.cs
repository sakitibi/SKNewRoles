using Godot;
using SKNewRoles2.Game.Network;
using SKNewRoles2.Game.UI;

namespace SKNewRoles2.Game.Handler
{
    public sealed class MainGameChatHandler(MainGameScene scene, RealtimeConnection connection, NodePath chatUIPath, Node2D lobbyManager)
    {
        private const ulong ChatSendCooldownMsec = 400;

        private readonly MainGameScene _scene = scene;
        private readonly RealtimeConnection _connection = connection;
        private readonly NodePath _chatUIPath = chatUIPath;

        private ChatUI _chatUI;
        private ulong _lastChatSendMsec = 0;

        public bool IsInputFocused => _chatUI != null && GodotObject.IsInstanceValid(_chatUI) && _chatUI.IsInputFocused;

        public void Initialize()
        {
            if (_scene == null || !GodotObject.IsInstanceValid(_scene)) return;

            _chatUI = _scene.GetNode<ChatUI>(_chatUIPath);
            _chatUI.OnMessageSubmitted += HandleChatMessageSubmitted;

            if (_connection != null)
            {
                _connection?.OnChatMessageReceived += HandleChatMessageReceived;
            }
        }

        public void Dispose()
        {
            if (_chatUI != null && GodotObject.IsInstanceValid(_chatUI))
            {
                _chatUI.OnMessageSubmitted -= HandleChatMessageSubmitted;
            }

            if (_connection != null)
            {
                _connection?.OnChatMessageReceived -= HandleChatMessageReceived;
            }
        }

        public bool TryHandleUnhandledInput(InputEvent @event, bool isMenuOpen)
        {
            if (_chatUI == null || !GodotObject.IsInstanceValid(_chatUI))
            {
                return false;
            }

            if (_chatUI.IsInputFocused)
            {
                if (@event is InputEventKey escKey && escKey.Pressed && !escKey.Echo && escKey.Keycode == Key.Escape)
                {
                    _chatUI.CloseInput();
                    _scene.GetViewport()?.SetInputAsHandled();
                }
                return true;
            }

            if (!isMenuOpen && @event is InputEventKey chatKey && chatKey.Pressed && !chatKey.Echo)
            {
                if (chatKey.Keycode == Key.Enter || chatKey.Keycode == Key.KpEnter)
                {
                    _chatUI.OpenInput();
                    _scene.GetViewport()?.SetInputAsHandled();
                    return true;
                }

                if (chatKey.Keycode == Key.T || chatKey.Keycode == Key.Slash)
                {
                    _chatUI.ToggleChatExpanded();
                    _scene.GetViewport()?.SetInputAsHandled();
                    return true;
                }
            }

            return false;
        }

        private void HandleChatMessageSubmitted(string text)
        {
            if (string.IsNullOrWhiteSpace(text)) return;

            ulong now = Time.GetTicksMsec();
            if (now - _lastChatSendMsec < ChatSendCooldownMsec)
            {
                if (_chatUI != null && GodotObject.IsInstanceValid(_chatUI))
                {
                    _chatUI.AppendSystemMessage("短時間に連続で送信することはできません。");
                }
                return;
            }
            _lastChatSendMsec = now;

            string senderId = MainGameScene.GetMyUserId();
            string senderName = ResolveDisplayName(senderId);

            if (_chatUI != null && GodotObject.IsInstanceValid(_chatUI))
            {
                _chatUI.AppendChatMessage(senderName, text, "all");
            }

            _ = RealtimeBroadcaster.SendChatMessageAsync(_connection, senderId, senderName, text, "all");
        }
        private void HandleChatMessageReceived(string senderId, string senderName, string message, string channel)
        {
            if (_scene == null || !GodotObject.IsInstanceValid(_scene)) return;
            if (_chatUI == null || !GodotObject.IsInstanceValid(_chatUI)) return;

            if (_scene.Usernames[senderId] == null)
            {
                GD.Print("Usernames[senderId] がnullなので、Usernames[senderId]にsenderNameを代入します。");
                lobbyManager.Call("update_remote_player_username", senderId, senderName);
                _scene.Usernames[senderId] = senderName;
            }

            string resolvedName = !string.IsNullOrEmpty(senderName)
                ? senderName
                : ResolveDisplayName(senderId);

            _chatUI.AppendChatMessage(resolvedName, message, channel);
        }

        private string ResolveDisplayName(string userId)
        {
            if (_scene?.Usernames != null &&
                _scene.Usernames.TryGetValue(userId, out string name) &&
                !string.IsNullOrEmpty(name))
            {
                return name;
            }
            return userId;
        }
    }
}