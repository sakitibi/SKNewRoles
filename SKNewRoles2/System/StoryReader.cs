using Godot;
using SKNewRoles2.Game.BGM;
using SKNewRoles2.SNRSystem.OreUI;
using System;
using System.Collections.Generic;
using System.IO.Compression;
using System.Text;
using System.Threading.Tasks;

namespace SKNewRoles2.SNRSystem
{
    public partial class StoryReader : Control
    {
        private static readonly string[] LineSeparators = ["\r\n", "\r", "\n"];

        private RichTextLabel _storyLabel;
        private Button _nextButton;
        private Button _skipButton;
        private BGMManager _bgmManager;
        private OreUIButtonAnimation _buttonAnimation;

        private List<string> _storyPages = [];
        private int _currentPageIndex = 0;
        private bool _isTransitioning = false;

        private const string DefaultStoryPath = "res://Resources/Stories/first_story.txt.br";
        private const string ModStoryPath = "user://mods/first_story.br";

        public override async void _Ready()
        {
            _storyLabel = GetNode<RichTextLabel>("MarginContainer/VBoxContainer/StoryPanel/MarginContainer/StoryLabel");
            _nextButton = GetNode<Button>("MarginContainer/VBoxContainer/ButtonContainer/NextButton");
            _skipButton = GetNode<Button>("MarginContainer/VBoxContainer/ButtonContainer/SkipButton");
            _bgmManager = GetNode<BGMManager>("BGMManager");
            _buttonAnimation = GetNode<OreUIButtonAnimation>("ButtonAnimation");

            if (_nextButton != null)
            {
                _nextButton.Pressed += OnNextButtonPressed;
                _buttonAnimation?.SetupButtonAnimation(_nextButton);
                OreUiThemeHelper.ApplyOreUiTheme(_nextButton, OreUiButtonVariant.Primary);
            }

            if (_skipButton != null)
            {
                _skipButton.Pressed += OnSkipButtonPressed;
                _buttonAnimation?.SetupButtonAnimation(_skipButton);
                OreUiThemeHelper.ApplyOreUiTheme(_nextButton, OreUiButtonVariant.Secondary);
            }

            await LoadStoryData();
            ShowCurrentPage();
        }

        private async Task LoadStoryData()
        {
            string targetPath = DefaultStoryPath;

            if (FileAccess.FileExists(ModStoryPath))
            {
                targetPath = ModStoryPath;
                GD.Print("[StoryReader] MODストーリー(.br)を検知しました: " + ModStoryPath);
            }

            if (!FileAccess.FileExists(targetPath))
            {
                GD.PrintErr("[StoryReader] ストーリーファイルが見つかりません: " + targetPath);
                _storyPages = ["ストーリーファイルの読み込みに失敗しました。"];
                return;
            }

            try
            {
                byte[] compressedBytes;
                using (FileAccess file = FileAccess.Open(targetPath, FileAccess.ModeFlags.Read))
                {
                    if (file == null)
                    {
                        GD.PrintErr("[StoryReader] ストーリーファイルを開けませんでした: " + targetPath);
                        _storyPages = ["ストーリーファイルの読み込みに失敗しました。"];
                        return;
                    }

                    compressedBytes = file.GetBuffer((long)file.GetLength());
                }

                string decompressedText = await DecompressBrotliAsync(compressedBytes);

                _storyPages.Clear();

                string[] lines = decompressedText.Split(LineSeparators, StringSplitOptions.RemoveEmptyEntries);

                foreach (string line in lines)
                {
                    string trimmed = line.Trim();
                    if (!string.IsNullOrEmpty(trimmed))
                    {
                        _storyPages.Add(trimmed);
                    }
                }
            }
            catch (Exception e)
            {
                GD.PrintErr("[StoryReader] Brotli解凍中にエラーが発生しました: " + e.Message);
                _storyPages = ["ストーリーファイルの解凍に失敗しました。"];
                return;
            }

            if (_storyPages.Count == 0)
            {
                _storyPages.Add("ストーリーテキストが空です。");
            }
        }

        private static async Task<string> DecompressBrotliAsync(byte[] compressedData)
        {
            using System.IO.MemoryStream inputStream = new(compressedData);
            using BrotliStream brotliStream = new(inputStream, CompressionMode.Decompress);
            using System.IO.MemoryStream outputStream = new();

            await brotliStream.CopyToAsync(outputStream);
            byte[] decompressedBytes = outputStream.ToArray();

            return Encoding.UTF8.GetString(decompressedBytes);
        }

        private void ShowCurrentPage()
        {
            if (_currentPageIndex < _storyPages.Count)
            {
                if (_storyLabel != null)
                {
                    _storyLabel?.Text = _storyPages[_currentPageIndex];
                }

                if (_currentPageIndex == _storyPages.Count - 1 && _nextButton != null)
                {
                    _nextButton.Text = "次へ進む";
                }
            }
            else
            {
                ProceedToLobbySelect();
            }
        }

        private void OnNextButtonPressed()
        {
            if (_isTransitioning) return;

            uint[] buttonClickSoundIdx = [5U];
            _ = _bgmManager?.PlayBgm(2.0f, buttonClickSoundIdx, false);
            _currentPageIndex++;
            ShowCurrentPage();
        }

        private async void OnSkipButtonPressed()
        {
            if (_isTransitioning) return;
            _isTransitioning = true;

            if (_nextButton != null) _nextButton?.Disabled = true;
            if (_skipButton != null) _skipButton?.Disabled = true;

            uint[] buttonClickSoundIdx = [5];
            _ = _bgmManager?.PlayBgm(2.0f, buttonClickSoundIdx, false);
            await Task.Delay(250);
            ProceedToLobbySelect();
        }

        private void ProceedToLobbySelect()
        {
            if (!IsInsideTree()) return;

            Error error = GetTree().ChangeSceneToFile("res://Scenes/LobbySelect.tscn");
            if (error != Error.Ok)
            {
                _isTransitioning = false;
                if (_nextButton != null) _nextButton?.Disabled = false;
                if (_skipButton != null) _skipButton?.Disabled = false;
                GD.PrintErr("ロビー選択画面への遷移に失敗しました: " + error);
            }
        }

        public override void _ExitTree()
        {
            _isTransitioning = true;

            if (_nextButton != null && IsInstanceValid(_nextButton))
            {
                _nextButton.Pressed -= OnNextButtonPressed;
            }

            if (_skipButton != null && IsInstanceValid(_skipButton))
            {
                _skipButton.Pressed -= OnSkipButtonPressed;
            }

            _storyPages.Clear();
            _storyLabel = null;
            _nextButton = null;
            _skipButton = null;
            _bgmManager = null;
            _buttonAnimation = null;

            base._ExitTree();
        }
    }
}