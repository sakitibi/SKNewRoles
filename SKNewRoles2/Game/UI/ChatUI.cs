using System;
using System.Collections.Generic;
using Godot;
using SKNewRoles2.SNRSystem.OreUI;

namespace SKNewRoles2.Game.UI
{
    public partial class ChatUI : Control
    {
        private const int CompactMaxMessages = 5;
        private const int ExpandedMaxMessages = 14;
        private const double CompactMessageLifetimeSec = 10.0;

        [Export] private NodePath _historyLabelPath = "ChatContainer/ChatHistoryPanel/ChatHistoryLabel";
        [Export] private NodePath _inputPanelPath = "ChatContainer/ChatInputPanel";
        [Export] private NodePath _inputLinePath = "ChatContainer/ChatInputPanel/ChatInputLine";
        [Export] private MainGameScene _scene;

        private RichTextLabel _historyLabel;
        private Panel _historyPanel;
        private Panel _inputPanel;
        private LineEdit _inputLine;

        private readonly ChatHistoryBuffer _historyBuffer = new(
            CompactMaxMessages,
            ExpandedMaxMessages,
            CompactMessageLifetimeSec
        );

        private bool _isChatExpanded = false;
        private bool _isInputOpen = false;
        private int _maxMessageLength = 200;

        public event Action<string> OnMessageSubmitted;
        public event Action<bool> OnInputFocusChanged;
        public event Action<bool> OnChatExpandedChanged;

        public bool IsChatExpanded => _isChatExpanded;
        public bool IsInputFocused => _isInputOpen;

        public override void _Ready()
        {
            MouseFilter = MouseFilterEnum.Ignore;

            _historyPanel = GetNode<Panel>("ChatContainer/ChatHistoryPanel");
            _historyLabel = GetNode<RichTextLabel>(_historyLabelPath);
            _inputPanel = GetNode<Panel>(_inputPanelPath);
            _inputLine = GetNode<LineEdit>(_inputLinePath);

            OreUiThemeHelper.ApplyOreUiThemeInput(_inputLine);

            _historyPanel.MouseFilter = MouseFilterEnum.Ignore;
            _historyLabel.BbcodeEnabled = true;
            _historyLabel.ScrollFollowing = true;
            _historyLabel.SelectionEnabled = false;
            _historyLabel.MouseFilter = MouseFilterEnum.Ignore;

            _inputLine.MaxLength = _maxMessageLength;
            _inputLine.ClearButtonEnabled = true;
            _inputLine.TextSubmitted += HandleTextSubmitted;

            ApplyChatExpandedState(false, focusInput: false);
        }

        public override void _Process(double delta)
        {
            if (_isChatExpanded) return;

            double now = Time.GetTicksMsec() / 1000.0;
            if (_historyBuffer.RemoveExpiredCompactMessages(now))
            {
                RefreshHistoryLabel(now);
            }
        }

        public void SetChatExpanded(bool expanded)
        {
            if (_isChatExpanded == expanded) return;
            ApplyChatExpandedState(expanded, focusInput: expanded);
        }

        public void ToggleChatExpanded()
        {
            SetChatExpanded(!_isChatExpanded);
        }

        public void SetMaxMessageLength(int maxLength)
        {
            _maxMessageLength = Math.Max(1, maxLength);
            if (_inputLine != null)
            {
                _inputLine?.MaxLength = _maxMessageLength;
            }
        }

        public void OpenInput()
        {
            if (_inputPanel == null || _inputLine == null) return;

            if (!_isChatExpanded)
            {
                ApplyChatExpandedState(true, focusInput: false);
            }

            SetInputOpen(true);
            _inputLine.Text = string.Empty;
            _inputLine.GrabFocus();
        }

        public void CloseInput()
        {
            if (_inputPanel == null || _inputLine == null) return;

            if (_isInputOpen)
            {
                _inputLine.ReleaseFocus();
                _inputLine.Text = string.Empty;
                SetInputOpen(false);
            }

            if (_isChatExpanded)
            {
                ApplyChatExpandedState(false, focusInput: false);
            }
        }

        public void AppendChatMessage(
            string senderName,
            string message,
            string channel = "all",
            string textColor = "#CCCCCC"
        )
        {
            if (_historyLabel == null || string.IsNullOrWhiteSpace(message)) return;

            string formatted = ChatMessageFormatter.FormatMessage(
                senderName, message, channel, textColor
            );
            double now = Time.GetTicksMsec() / 1000.0;

            _historyBuffer.Add(formatted, now);
            RefreshHistoryLabel(now);
        }

        public void AppendSystemMessage(string message)
        {
            AppendChatMessage("System", message, "system");
        }

        public void ClearHistory()
        {
            _historyBuffer.Clear();
            if (_historyLabel != null)
            {
                _historyLabel?.Clear();
            }
        }

        private void ApplyChatExpandedState(bool expanded, bool focusInput)
        {
            GD.Print($"[ChatUI] ApplyChatExpandedState: expanded={expanded}, focusInput={focusInput}, path={GetPath()}");
            _isChatExpanded = expanded;

            if (_inputPanel != null)
            {
                _inputPanel.Visible = expanded;
                GD.Print($"[ChatUI] _inputPanel={_inputPanel.GetPath()}, Visible={_inputPanel.Visible}");
            }
            else
            {
                GD.PrintErr($"[ChatUI] _inputPanel が null です (path={_inputPanelPath})");
            }

            if (_inputLine != null)
            {
                _inputLine.Visible = expanded;
                GD.Print($"[ChatUI] line={_inputLine.GetPath()} vis={_inputLine.Visible}");
            }

            if (expanded)
            {
                if (focusInput && _inputLine != null)
                {
                    SetInputOpen(true);
                    _inputLine.Text = string.Empty;
                    _inputLine.GrabFocus();
                }
            }
            else if (_isInputOpen)
            {
                _inputLine?.ReleaseFocus();
                if (_inputLine != null)
                {
                    _inputLine?.Text = string.Empty;
                }
                SetInputOpen(false);
            }

            double now = Time.GetTicksMsec() / 1000.0;
            if (!_isChatExpanded)
            {
                _historyBuffer.RemoveExpiredCompactMessages(now);
            }

            RefreshHistoryLabel(now);
            OnChatExpandedChanged?.Invoke(_isChatExpanded);
        }

        private void RefreshHistoryLabel(double nowSec)
        {
            if (_historyLabel == null) return;

            _historyLabel.Clear();
            List<string> visibleLines = _historyBuffer.GetVisibleLines(_isChatExpanded, nowSec);

            foreach (string line in visibleLines)
            {
                _historyLabel.AppendText($"{line}\n");
            }
        }

        private void HandleTextSubmitted(string text)
        {
            string playerId = MainGameScene.GetMyUserId();
            string textFixed = $"[{_scene.Usernames[playerId]}] {text}";
            string trimmed = textFixed?.Trim() ?? string.Empty;
            CloseInput();

            GD.Print($"チャットを送信します {trimmed}");

            if (!string.IsNullOrEmpty(trimmed))
            {
                OnMessageSubmitted?.Invoke(trimmed);
            }
        }

        private void SetInputOpen(bool open)
        {
            if (_isInputOpen == open) return;
            _isInputOpen = open;
            OnInputFocusChanged?.Invoke(_isInputOpen);
        }

        public override void _ExitTree()
        {
            if (_inputLine != null)
            {
                _inputLine?.TextSubmitted -= HandleTextSubmitted;
            }
            base._ExitTree();
        }
    }
}