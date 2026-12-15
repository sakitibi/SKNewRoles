using Godot;
using SKNewRoles2.Game.Handler;
using SKNewRoles2.Game.Network;

namespace SKNewRoles2.Game
{
    public partial class MainGameSceneChat(MainGameScene scene, RealtimeConnection connection)
    {
        internal MainGameChatHandler ChatHandler;

        public bool IsChatInputFocused => ChatHandler?.IsInputFocused ?? false;

        internal void InitializeChatHandler()
        {
            ChatHandler = new(scene, connection, scene.ChatUIPath);
            ChatHandler.Initialize();
        }

        internal void DisposeChatHandler()
        {
            ChatHandler?.Dispose();
            ChatHandler = null;
        }
    }
}