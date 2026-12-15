namespace SKNewRoles2.Game.UI
{
    internal static class ChatMessageFormatter
    {
        public static string FormatMessage(string senderName, string message, string channel = "all")
        {
            string safeName = EscapeBbcode(string.IsNullOrWhiteSpace(senderName) ? "Unknown" : senderName);
            string safeMessage = EscapeBbcode(message ?? string.Empty);

            string channelPrefix = channel switch
            {
                "faction" => "[color=#FF7777][陣営][/color] ",
                "dead" => "[color=#99AAFF][霊界][/color] ",
                "system" => "[color=#CCCCCC][システム][/color] ",
                _ => string.Empty
            };

            return channel == "system"
                ? $"{channelPrefix}{safeMessage}"
                : $"{channelPrefix}[b]{safeName}[/b]: {safeMessage}";
        }

        public static string EscapeBbcode(string input)
        {
            return (input ?? string.Empty)
                .Replace("[", "[lb]")
                .Replace("]", "[rb]");
        }
    }
}