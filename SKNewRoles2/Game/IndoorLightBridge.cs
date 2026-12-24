using Godot;
using System;

namespace SKNewRoles2.Game
{
	public partial class IndoorLightBridge : Node
	{
		public const int MinLightLevel = 0;
		public const int MaxLightLevel = 15;

		[Export] private NodePath _indoorLightControllerPath = new("../IndoorLightController");
		[Export] private NodePath _dayNightManagerPath = new("../DayNightCycleManager");
		[Export] private NodePath _chunkManagerPath = new("../ChunkManager");
		[Export] private int _defaultDecayPerStep = 2;
		[Export] private Vector3I _defaultMinBound = new(-64, -64, -64);
		[Export] private Vector3I _defaultMaxBound = new(64, 320, 64);

		private Node _lightController;

		public override void _Ready()
		{
			_lightController = ResolveLightController();
			if (_lightController == null)
			{
				GD.PushWarning("⚠️ [IndoorLightBridge] IndoorLightController が見つかりませんでした。");
				return;
			}

			BindDependencies();
			ConfigureLight(voxelSize: 1.0f, decayPerStep: _defaultDecayPerStep, nightAmbientFactor: 0.15f);
			SetBounds(_defaultMinBound, _defaultMaxBound);
		}

		public void BindDependencies()
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return;

			if (!_dayNightManagerPath.IsEmpty)
			{
				_lightController.Set("day_night_manager_path", _dayNightManagerPath);
			}

			if (!_chunkManagerPath.IsEmpty)
			{
				Node cm = GetNodeOrNull(_chunkManagerPath);
				if (cm != null && IsInstanceValid(cm))
				{
					_lightController.Call("set_chunk_manager", cm);
				}
			}
		}

		public void ConfigureLight(float voxelSize = 1.0f, int decayPerStep = 2, float nightAmbientFactor = 0.15f)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return;

			_lightController.Set("voxel_size", voxelSize);
			_lightController.Set("decay_per_step", Math.Clamp(decayPerStep, 1, MaxLightLevel));
			_lightController.Set("night_ambient_factor", Math.Clamp(nightAmbientFactor, 0.0f, 1.0f));
		}

		public void SetBounds(Vector3I minBound, Vector3I maxBound)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return;

			_lightController.Call("set_bounds", minBound, maxBound);
		}

		public void RebuildSkylight()
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return;

			_lightController.Call("rebuild_skylight");
		}

		public int GetLightLevelAtBlock(Vector3I blockPos)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return MaxLightLevel;

			int level = _lightController.Call("get_light_level_at_block_pos", blockPos).AsInt32();
			return Math.Clamp(level, MinLightLevel, MaxLightLevel);
		}

		public int GetLightLevelAtWorld(Vector3 worldPos)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
			{
				GD.PrintErr($"[GetLightLevelAtWorld] _lightController invalid at {worldPos}");
				return MaxLightLevel;
			}

			int level = _lightController.Call("get_light_level_at_world_pos", worldPos).AsInt32();
			return Math.Clamp(level, MinLightLevel, MaxLightLevel);
		}

		public float GetLightNormalizedAtBlock(Vector3I blockPos)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return 1.0f;

			return _lightController.Call("get_light_at_block_pos", blockPos).AsSingle();
		}

		public float GetLightNormalizedAtWorld(Vector3 worldPos)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return 1.0f;

			return _lightController.Call("get_light_at_world_pos", worldPos).AsSingle();
		}

		public void ApplyTintToNode(Node target, Vector3 worldPos, Color? baseColor = null)
		{
			if (_lightController == null || !IsInstanceValid(_lightController) || target == null)
				return;

			_lightController.Call("apply_tint_to_node", target, worldPos, baseColor ?? Colors.White);
		}

		private Node ResolveLightController()
		{
			if (!_indoorLightControllerPath.IsEmpty)
			{
				Node byPath = GetNodeOrNull(_indoorLightControllerPath);
				if (byPath != null)
					return byPath;
			}

			return GetParent()?.FindChild("IndoorLightController", recursive: true, owned: false);
		}

		public void MarkDirtyRange(Vector3I minPos, Vector3I maxPos)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return;

			if (_lightController.HasMethod("mark_dirty_range"))
			{
				_lightController.Call("mark_dirty_range", minPos, maxPos);
			}
		}

		public void RebuildSkylightDirty()
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return;

			if (_lightController.HasMethod("rebuild_skylight_dirty"))
			{
				_lightController.Call("rebuild_skylight_dirty");
			}
			else
			{
				RebuildSkylight();
			}
		}

		public void OnChunkLoaded(
			Vector3I chunkMinWorldPos,
			Vector3I chunkMaxWorldPos,
			bool expandBoundsIfNeeded = false,
			bool flushImmediately = true
		)
		{
			if (_lightController == null || !IsInstanceValid(_lightController))
				return;

			if (expandBoundsIfNeeded)
			{
				Vector3I newMin = new(
					Math.Min(_defaultMinBound.X, chunkMinWorldPos.X),
					_defaultMinBound.Y,
					Math.Min(_defaultMinBound.Z, chunkMinWorldPos.Z)
				);
				Vector3I newMax = new(
					Math.Max(_defaultMaxBound.X, chunkMaxWorldPos.X),
					_defaultMaxBound.Y,
					Math.Max(_defaultMaxBound.Z, chunkMaxWorldPos.Z)
				);
				_defaultMinBound = newMin;
				_defaultMaxBound = newMax;
				SetBounds(_defaultMinBound, _defaultMaxBound);
			}

			if (_lightController.HasMethod("mark_dirty_range"))
			{
				_lightController.Call("mark_dirty_range", chunkMinWorldPos, chunkMaxWorldPos);
				if (flushImmediately)
				{
					RebuildSkylightDirty();
				}
			}
			else if (flushImmediately)
			{
				RebuildSkylight();
			}
		}
	}
}