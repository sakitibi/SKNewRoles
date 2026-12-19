using Godot;
using SKNewRoles2.Game.Handler;
using SKNewRoles2.Game.Network;
using SKNewRoles2.Game.UI;

namespace SKNewRoles2.Game
{
    public partial class MainGameSceneChat(MainGameScene scene, RealtimeConnection connection, Node2D lobbyManager)
    {
        internal MainGameChatHandler ChatHandler;

        public ChatUI ChatUI => scene?.GetNodeOrNull<ChatUI>(scene.ChatUIPath);
        public bool IsChatInputFocused => ChatHandler?.IsInputFocused ?? false;
        public bool IsChatExpanded => ChatUI?.IsChatExpanded ?? false;

        internal void InitializeChatHandler()
        {
            ChatHandler = new(scene, connection, scene.ChatUIPath, lobbyManager);
            ChatHandler.Initialize();
        }

        public void ToggleChatExpanded()
        {
            ChatUI?.ToggleChatExpanded();
        }

        internal void DisposeChatHandler()
        {
            ChatHandler?.Dispose();
            ChatHandler = null;
        }
    }
}