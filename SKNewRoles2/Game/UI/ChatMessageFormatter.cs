using System;
using System.Drawing;

namespace SKNewRoles2.Game.UI
{
    internal static class ChatMessageFormatter
    {
        public static string FormatMessage(
            string senderName,
            string message,
            string channel = "all",
            string textColor = "#CCCCCC"
        )
        {
            string displayName = string.IsNullOrWhiteSpace(senderName) ? "Unknown" : senderName;
            string displayMessage = message ?? string.Empty;
            string embeddedSenderPrefix = $"[{displayName}] ";

            if (displayMessage.StartsWith(embeddedSenderPrefix, StringComparison.Ordinal))
            {
                displayMessage = displayMessage[embeddedSenderPrefix.Length..];
            }

            string safeName = EscapeBbcode(displayName);
            string safeMessage = EscapeBbcode(displayMessage);

            string channelPrefix = channel switch
            {
                "faction" => $"[color={textColor}][陣営][/color] ",
                "dead" => $"[color={textColor}][霊界][/color] ",
                "system" => $"[color={textColor}][システム][/color] ",
                _ => string.Empty
            };

            return channel == "all"
                ? $"{channelPrefix}[b][lb]{safeName}[rb][/b] {safeMessage}"
                : $"{channelPrefix}{safeMessage}";
        }

        public static string EscapeBbcode(string input)
        {
            return (input ?? string.Empty)
                .Replace("[", "[lb]")
                .Replace("]", "[rb]");
        }
    }
}