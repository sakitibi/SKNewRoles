using System.Threading.Tasks;
using Godot;
using SKNewRoles2.Game.BGM;
using SKNewRoles2.SNRSystem.OreUI;

namespace SKNewRoles2.SNRSystem
{
    public partial class Home : Control
    {
        private Button _startButton;
        private Button _exitButton;
        private OreUIButtonAnimation _buttonAnimation;
        private readonly BGMManager _bgmManager = new();
        private readonly uint[] BGMList = [
            1U, 2U, 3U,
        ];

        private bool _isBusy = false;

        public override void _Ready()
        {
            string basePath = "MarginContainer/VBoxContainer/HomePanel/";

            _buttonAnimation = GetNode<OreUIButtonAnimation>("ButtonAnimation");
            _startButton = GetNode<Button>(basePath + "StartButton");
            _exitButton = GetNode<Button>(basePath + "ExitButton");

            if (_startButton != null)
            {
                _buttonAnimation?.SetupButtonAnimation(_startButton);
                OreUiThemeHelper.ApplyOreUiTheme(_startButton, OreUiButtonVariant.Primary);
                _startButton.Pressed += OnStartButtonPressed;
            }

            if (_exitButton != null)
            {
                _buttonAnimation?.SetupButtonAnimation(_exitButton);
                OreUiThemeHelper.ApplyOreUiTheme(_exitButton, OreUiButtonVariant.Destructive);
                _exitButton.Pressed += QuitGame;
            }

            AddChild(_bgmManager);
            _ = _bgmManager.PlayBgm(1.0f, BGMList);
        }

        private async void OnStartButtonPressed()
        {
            if (_isBusy) return;
            _isBusy = true;

            if (_startButton != null) _startButton?.Disabled = true;
            if (_exitButton != null) _exitButton?.Disabled = true;

            uint[] buttonClickSoundIdx = [5U];
            _ = _bgmManager.PlayBgm(2.0f, buttonClickSoundIdx, false);
            await Task.Delay(250);

            if (!IsInsideTree()) return;

            string storyScenePath = "res://Scenes/StoryReader.tscn";
            Error error = GetTree().ChangeSceneToFile(storyScenePath);

            if (error != Error.Ok)
            {
                _isBusy = false;
                if (_startButton != null) _startButton?.Disabled = false;
                if (_exitButton != null) _exitButton?.Disabled = false;
                GD.PrintErr("シーンの切り替えに失敗しました: " + error);
            }
        }

        private async void QuitGame()
        {
            if (_isBusy) return;
            _isBusy = true;

            if (_startButton != null) _startButton?.Disabled = true;
            if (_exitButton != null) _exitButton?.Disabled = true;

            uint[] buttonClickSoundIdx = [5U];
            _ = _bgmManager.PlayBgm(2.0f, buttonClickSoundIdx, false);
            await Task.Delay(250);

            if (!IsInsideTree()) return;
            GetTree().Quit();
        }

        public override void _ExitTree()
        {
            _isBusy = true;

            if (_startButton != null && IsInstanceValid(_startButton))
            {
                _startButton.Pressed -= OnStartButtonPressed;
            }

            if (_exitButton != null && IsInstanceValid(_exitButton))
            {
                _exitButton.Pressed -= QuitGame;
            }

            if (_bgmManager != null && IsInstanceValid(_bgmManager))
            {
                _bgmManager.StopBgm();
                if (_bgmManager.IsInsideTree())
                {
                    _bgmManager.QueueFree();
                }
            }

            base._ExitTree();
        }
    }
}