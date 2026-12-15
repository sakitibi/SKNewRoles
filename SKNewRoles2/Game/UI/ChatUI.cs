using System;
using Godot;

namespace SKNewRoles2.Game.Chat
{
    public partial class ChatUI : Control
    {
        [Export] private NodePath _historyLabelPath = "ChatContainer/ChatHistoryPanel/ChatHistoryLabel";
        [Export] private NodePath _inputPanelPath = "ChatContainer/ChatInputPanel";
        [Export] private NodePath _inputLinePath = "ChatContainer/ChatInputPanel/ChatInputLine";

        private RichTextLabel _historyLabel;
        private PanelContainer _inputPanel;
        private LineEdit _inputLine;

        private bool _isInputOpen = false;
        private int _maxMessageLength = 200;

        public event Action<string> OnMessageSubmitted;
        public event Action<bool> OnInputFocusChanged;

        public bool IsInputFocused => _isInputOpen;

        public override void _Ready()
        {
            MouseFilter = MouseFilterEnum.Ignore;

            _historyLabel = GetNode<RichTextLabel>(_historyLabelPath);
            _inputPanel = GetNode<PanelContainer>(_inputPanelPath);
            _inputLine = GetNode<LineEdit>(_inputLinePath);

            _historyLabel.BbcodeEnabled = true;
            _historyLabel.ScrollFollowing = true;
            _historyLabel.SelectionEnabled = false;
            _historyLabel.MouseFilter = MouseFilterEnum.Ignore;

            _inputLine.MaxLength = _maxMessageLength;
            _inputLine.ClearButtonEnabled = true;
            _inputLine.TextSubmitted += HandleTextSubmitted;

            SetInputOpen(false);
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
            if (_isInputOpen) return;

            SetInputOpen(true);
            _inputLine.Text = string.Empty;
            _inputLine.GrabFocus();
        }

        public void CloseInput()
        {
            if (_inputPanel == null || _inputLine == null) return;
            if (!_isInputOpen) return;

            _inputLine.ReleaseFocus();
            _inputLine.Text = string.Empty;
            SetInputOpen(false);
        }

        public void AppendChatMessage(string senderName, string message, string channel = "all")
        {
            if (_historyLabel == null || string.IsNullOrWhiteSpace(message)) return;

            string safeName = EscapeBbcode(string.IsNullOrWhiteSpace(senderName) ? "Unknown" : senderName);
            string safeMessage = EscapeBbcode(message);

            string channelPrefix = channel switch
            {
                "faction" => "[color=#FF7777][陣営][/color] ",
                "dead" => "[color=#99AAFF][霊界][/color] ",
                "system" => "[color=#CCCCCC][システム][/color] ",
                _ => string.Empty
            };

            if (channel == "system")
            {
                _historyLabel.AppendText($"{channelPrefix}{safeMessage}\n");
            }
            else
            {
                _historyLabel.AppendText($"{channelPrefix}[b]{safeName}[/b]: {safeMessage}\n");
            }
        }

        public void AppendSystemMessage(string message)
        {
            AppendChatMessage("System", message, "system");
        }

        public void ClearHistory()
        {
            if (_historyLabel != null)
            {
                _historyLabel?.Clear();
            }
        }

        private void HandleTextSubmitted(string text)
        {
            string trimmed = text?.Trim() ?? string.Empty;
            CloseInput();

            if (!string.IsNullOrEmpty(trimmed))
            {
                OnMessageSubmitted?.Invoke(trimmed);
            }
        }

        private void SetInputOpen(bool open)
        {
            if (_isInputOpen == open) return;
            _isInputOpen = open;

            if (_inputPanel != null)
            {
                _inputPanel?.Visible = open;
            }

            OnInputFocusChanged?.Invoke(_isInputOpen);
        }

        private static string EscapeBbcode(string input)
        {
            return (input ?? string.Empty)
                .Replace("[", "[lb]")
                .Replace("]", "[rb]");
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