using System;
using System.Collections.Generic;

namespace SKNewRoles2.Game.UI
{
    internal sealed class ChatHistoryBuffer(
        int compactMaxMessages = 5,
        int expandedMaxMessages = 14,
        double compactMessageLifetimeSec = 10.0)
    {
        private sealed class ChatEntry
        {
            public string BbcodeText { get; init; }
            public double CreatedAtSec { get; init; }
        }

        private readonly List<ChatEntry> _entries = [];
        private readonly int _compactMaxMessages = Math.Max(1, compactMaxMessages);
        private readonly int _expandedMaxMessages = Math.Max(1, expandedMaxMessages);
        private readonly double _compactMessageLifetimeSec = Math.Max(0.1, compactMessageLifetimeSec);

        public void Add(string bbcodeText, double createdAtSec)
        {
            _entries.Add(new ChatEntry
            {
                BbcodeText = bbcodeText,
                CreatedAtSec = createdAtSec
            });

            TrimToExpandedLimit();
        }

        public void Clear()
        {
            _entries.Clear();
        }

        public bool RemoveExpiredCompactMessages(double nowSec)
        {
            bool removedAny = false;
            for (int i = _entries.Count - 1; i >= 0; i--)
            {
                if (nowSec - _entries[i].CreatedAtSec >= _compactMessageLifetimeSec)
                {
                    _entries.RemoveAt(i);
                    removedAny = true;
                }
            }
            return removedAny;
        }

        public List<string> GetVisibleLines(bool isExpanded, double nowSec)
        {
            List<string> visibleLines = [];

            if (isExpanded)
            {
                int startIndex = Math.Max(0, _entries.Count - _expandedMaxMessages);
                for (int i = startIndex; i < _entries.Count; i++)
                {
                    visibleLines.Add(_entries[i].BbcodeText);
                }
            }
            else
            {
                for (int i = _entries.Count - 1; i >= 0 && visibleLines.Count < _compactMaxMessages; i--)
                {
                    if (nowSec - _entries[i].CreatedAtSec < _compactMessageLifetimeSec)
                    {
                        visibleLines.Add(_entries[i].BbcodeText);
                    }
                }
                visibleLines.Reverse();
            }

            return visibleLines;
        }

        private void TrimToExpandedLimit()
        {
            int overflow = _entries.Count - _expandedMaxMessages;
            if (overflow > 0)
            {
                _entries.RemoveRange(0, overflow);
            }
        }
    }
}