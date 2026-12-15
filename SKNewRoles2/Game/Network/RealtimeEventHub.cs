using Godot;
using System;
using System.Collections.Generic;

namespace SKNewRoles2.Game.Network
{
    internal sealed class RealtimeEventHub
    {
        private readonly RealtimeMessageRouter _messageRouter = new();

        public Node VictoryManagerNode
        {
            get => _messageRouter.VictoryManagerNode;
            set => _messageRouter.VictoryManagerNode = value;
        }

        public event Action<string, string, uint> OnAttackReceived
        {
            add => _messageRouter.OnAttackReceived += value;
            remove => _messageRouter.OnAttackReceived -= value;
        }

        public event Action<string, float, float, float, float, float, float> OnTransformReceived
        {
            add => _messageRouter.OnTransformReceived += value;
            remove => _messageRouter.OnTransformReceived -= value;
        }

        public event Action<string, int, int> OnHpReceived
        {
            add => _messageRouter.OnHpReceived += value;
            remove => _messageRouter.OnHpReceived -= value;
        }

        public event Action<string, int, int> OnHungerReceived
        {
            add => _messageRouter.OnHungerReceived += value;
            remove => _messageRouter.OnHungerReceived -= value;
        }

        public event Action<string, int> OnHotbarSlotReceived
        {
            add => _messageRouter.OnHotbarSlotReceived += value;
            remove => _messageRouter.OnHotbarSlotReceived -= value;
        }

        public event Action<string, int, string, int> OnHotbarItemReceived
        {
            add => _messageRouter.OnHotbarItemReceived += value;
            remove => _messageRouter.OnHotbarItemReceived -= value;
        }

        public event Action<string, uint, uint> OnRoleAssignedReceived
        {
            add => _messageRouter.OnRoleAssignedReceived += value;
            remove => _messageRouter.OnRoleAssignedReceived -= value;
        }

        public event Action<string, Dictionary<string, string>> OnSkinReceived
        {
            add => _messageRouter.OnSkinReceived += value;
            remove => _messageRouter.OnSkinReceived -= value;
        }

        public event Action<string> OnPlayerLeaveReceived
        {
            add => _messageRouter.OnPlayerLeaveReceived += value;
            remove => _messageRouter.OnPlayerLeaveReceived -= value;
        }

        public event Action<int> OnGameOverReceived
        {
            add => _messageRouter.OnGameOverReceived += value;
            remove => _messageRouter.OnGameOverReceived -= value;
        }

        public event Action<string> OnPlayerInitCompleteReceived
        {
            add => _messageRouter.OnPlayerInitCompleteReceived += value;
            remove => _messageRouter.OnPlayerInitCompleteReceived -= value;
        }

        public event Action<string, string, string, string> OnChatMessageReceived
        {
            add => _messageRouter.OnChatMessageReceived += value;
            remove => _messageRouter.OnChatMessageReceived -= value;
        }

        public bool DispatchAndRoute(string message, bool currentJoined)
        {
            bool joined = currentJoined;
            RealtimeMessageDispatcher.ProcessMessage(message, ref joined);
            _messageRouter.RouteMessage(message);
            return joined;
        }
    }
}