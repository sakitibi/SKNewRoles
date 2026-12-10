using Godot;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;

namespace SKNewRoles2.Lobby
{
    public static class LobbyCountdownManager
    {
        private static Control CreateOverlay() => new()
        {
            AnchorLeft = 0,
            AnchorTop = 0,
            AnchorRight = 1,
            AnchorBottom = 1,
            MouseFilter = Control.MouseFilterEnum.Stop
        };

        private static TextureRect CreateCountdownTextureRect() => new()
        {
            AnchorLeft = 0.5f,
            AnchorTop = 0.5f,
            AnchorRight = 0.5f,
            AnchorBottom = 0.5f,
            GrowHorizontal = Control.GrowDirection.Both,
            GrowVertical = Control.GrowDirection.Both,
            ExpandMode = TextureRect.ExpandModeEnum.IgnoreSize,
            StretchMode = TextureRect.StretchModeEnum.KeepAspectCentered,
            CustomMinimumSize = new(700, 700),
            PivotOffset = new(350, 350),
        };

        /// <summary>
        /// 画面中央に3秒間のカウントダウン画像を順番に表示し、その後にゲームステージへ遷移します
        /// </summary>
        public static async Task StartCountdownAndTransitionAsync(
            Node3D lobbyRoomNode,
            Button startGameButton,
            Button leaveButton,
            IEnumerable<string> remotePlayerIds,
            Action cleanupAction
        )
        {
            if (!GodotObject.IsInstanceValid(lobbyRoomNode) || !lobbyRoomNode.IsInsideTree()) return;
            GD.Print("開始カウントダウンを始めます。");

            if (startGameButton != null && GodotObject.IsInstanceValid(startGameButton)) startGameButton.Disabled = true;
            if (leaveButton != null && GodotObject.IsInstanceValid(leaveButton)) leaveButton.Disabled = true;

            Control overlay = CreateOverlay();
            TextureRect countdownTextureRect = CreateCountdownTextureRect();
            overlay.AddChild(countdownTextureRect);
            lobbyRoomNode.AddChild(overlay);

            try
            {
                string[] counts = ["3", "2", "1"];
                foreach (string countStr in counts)
                {
                    if (!GodotObject.IsInstanceValid(lobbyRoomNode) || !lobbyRoomNode.IsInsideTree())
                    {
                        GD.Print("⚠️ [LobbyCountdownManager] カウントダウン中に lobbyRoomNode が無効になったため中断します。");
                        return;
                    }

                    string imagePath = $"user://game_asset/UI/countdown_{countStr}.png";

                    if (FileAccess.FileExists(imagePath))
                    {
                        string globalPath = ProjectSettings.GlobalizePath(imagePath);
                        Image img = Image.LoadFromFile(globalPath);
                        if (img != null && !img.IsEmpty() && GodotObject.IsInstanceValid(countdownTextureRect))
                        {
                            countdownTextureRect.Texture = ImageTexture.CreateFromImage(img);
                        }
                        else
                        {
                            GD.PrintErr($"⚠️ [LobbyCountdownManager] 画像の読み込みに失敗しました: {imagePath}");
                        }
                    }
                    else
                    {
                        GD.PrintErr($"⚠️ [LobbyCountdownManager] ファイルが存在しません: {imagePath}");
                    }

                    SceneTree tree = lobbyRoomNode.GetTree();
                    if (tree == null) return;

                    await lobbyRoomNode.ToSignal(tree.CreateTimer(1.0f), SceneTreeTimer.SignalName.Timeout);
                }

                if (!GodotObject.IsInstanceValid(lobbyRoomNode) || !lobbyRoomNode.IsInsideTree())
                {
                    GD.Print("⚠️ [LobbyCountdownManager] カウントダウン完了時に lobbyRoomNode が無効なため遷移をスキップします。");
                    return;
                }

                GD.Print("🚀 [LobbyCountdownManager] カウントダウン完了。ゲームステージへ遷移します。");
                LobbyNavigation.TransitionToGameStage(lobbyRoomNode.GetTree(), remotePlayerIds, cleanupAction);
            }
            finally
            {
                if (GodotObject.IsInstanceValid(overlay))
                {
                    overlay.QueueFree();
                }
            }
        }
    }
}