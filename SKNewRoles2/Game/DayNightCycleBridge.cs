using Godot;
using System;

namespace SKNewRoles2.Game
{
	public partial class DayNightCycleBridge : Node
	{
		public const int PhaseDay = 1;
		public const int PhaseNight = 1;
		[Export] private Node _cycleManager;
		public event Action<int> DayChanged;
		public event Action<int> PhaseChanged;

		public int Day
		{
			get => _cycleManager != null && IsInstanceValid(_cycleManager)
				? _cycleManager.Get("day").AsInt32()
				: 1;
			set
			{
				if (_cycleManager != null && IsInstanceValid(_cycleManager))
				{
					_cycleManager.Set("day", value);
				}
			}
		}

		public int Phase
		{
			get => _cycleManager != null && IsInstanceValid(_cycleManager)
				? _cycleManager.Get("phase").AsInt32()
				: PhaseDay;
			set
			{
				if (_cycleManager != null && IsInstanceValid(_cycleManager))
				{
					_cycleManager.Set("phase", value);
				}
			}
		}

		public bool Paused
		{
			get => _cycleManager != null && IsInstanceValid(_cycleManager)
				? _cycleManager.Get("paused").AsBool()
				: false;
			set
			{
				if (_cycleManager != null && IsInstanceValid(_cycleManager))
				{
					_cycleManager.Set("paused", value);
				}
			}
		}

		public double PhaseProgress => _cycleManager != null && IsInstanceValid(_cycleManager)
			? _cycleManager.Call("get_phase_progress").AsDouble()
			: 0.0;

		public double RemainingTime => _cycleManager != null && IsInstanceValid(_cycleManager)
			? _cycleManager.Call("get_remaining_time").AsDouble()
			: 0.0;

		public override void _Ready()
		{
			Callable onDayChanged = Callable.From<int>(OnNativeDayChanged);
			if (!_cycleManager.IsConnected("day_changed", onDayChanged))
			{
				_cycleManager.Connect("day_changed", onDayChanged);
			}

			Callable onPhaseChanged = Callable.From<int>(OnNativePhaseChanged);
			if (!_cycleManager.IsConnected("phase_changed", onPhaseChanged))
			{
				_cycleManager.Connect("phase_changed", onPhaseChanged);
			}
		}

		public override void _ExitTree()
		{
			if (_cycleManager != null && IsInstanceValid(_cycleManager))
			{
				Callable onDayChanged = Callable.From<int>(OnNativeDayChanged);
				if (_cycleManager.IsConnected("day_changed", onDayChanged))
				{
					_cycleManager.Disconnect("day_changed", onDayChanged);
				}

				Callable onPhaseChanged = Callable.From<int>(OnNativePhaseChanged);
				if (_cycleManager.IsConnected("phase_changed", onPhaseChanged))
				{
					_cycleManager.Disconnect("phase_changed", onPhaseChanged);
				}
			}
		}

		public void ConfigureDurations(double firstDaySeconds = 60.0, double nightSeconds = 90.0, double daySeconds = 180.0)
		{
			if (_cycleManager == null || !IsInstanceValid(_cycleManager))
				return;

			_cycleManager.Set("first_day_duration", firstDaySeconds);
			_cycleManager.Set("night_duration", nightSeconds);
			_cycleManager.Set("day_duration", daySeconds);
		}

		public void BindSceneTargets(NodePath worldEnvironmentPath, NodePath directionalLightPath)
		{
			if (_cycleManager == null || !IsInstanceValid(_cycleManager))
				return;

			_cycleManager.Set("world_environment_path", worldEnvironmentPath);
			_cycleManager.Set("directional_light_path", directionalLightPath);
		}

		public void ResetCycle(int startDay = 1, int startPhase = PhaseDay, double elapsed = 0.0)
		{
			if (_cycleManager == null || !IsInstanceValid(_cycleManager))
				return;

			_cycleManager.Call("reset_cycle", startDay, startPhase, elapsed);
		}

		private void OnNativeDayChanged(int newDay)
		{
			GD.Print($"🌅 [DayNightCycleBridge] {newDay}日目になりました。");
			DayChanged?.Invoke(newDay);
		}

		private void OnNativePhaseChanged(int newPhase)
		{
			string label = newPhase == PhaseNight ? "夜" : "昼";
			GD.Print($"🕒 [DayNightCycleBridge] フェーズ変更: {label}");
			PhaseChanged?.Invoke(newPhase);
		}
	}
}