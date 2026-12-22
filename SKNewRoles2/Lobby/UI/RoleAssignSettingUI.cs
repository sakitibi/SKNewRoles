using Godot;
using SKNewRoles2.Lobby.JOIN.Services.Realtime;
using System;
using System.Collections.Generic;

namespace SKNewRoles2.Lobby.UI
{
	public partial class RoleAssignSettingUI : Control
	{
		private sealed class RoleSliderBinding
		{
			public RoleAssignEntryDefinition Definition { get; init; }
			public Godot.Range Slider { get; init; }
			public Label ValueLabel { get; init; }
			public Node RowNode { get; init; }
		}

		private Control _rolesContainer;
		private Label _statusLabel;
		private Button _saveButton;
		public static bool IsRoleAssignSettingUIOpen { get; set; } = false;

		private readonly List<RoleAssignEntryDefinition> _defaultDefinitions =
		[
			new()
			{
				RoleId = RoleAssignRoleIds.FortuneTeller,
				DisplayName = "占い師",
				DefaultCount = 1,
				MinValue = 0,
				MaxValue = 5,
				IsModRole = false
			},
			new()
			{
				RoleId = RoleAssignRoleIds.Witch,
				DisplayName = "魔女",
				DefaultCount = 1,
				MinValue = 0,
				MaxValue = 5,
				IsModRole = false
			}
		];

		private readonly Dictionary<uint, RoleSliderBinding> _bindings = [];
		private readonly Dictionary<uint, RoleAssignEntryDefinition> _modDefinitions = [];
		private bool _isReady;
		private RoleAssignSliderFactory _roleAssignSliderFactory = new();

		public event Action<Dictionary<uint, ushort>> OnRoleSettingsSaved;
		public event Action CloseRequested;

		public Dictionary<uint, ushort> CurrentRoleAssignments { get; private set; } = new()
		{
			[RoleAssignRoleIds.FortuneTeller] = 1,
			[RoleAssignRoleIds.Witch] = 1
		};

		public override void _Ready()
		{
			_rolesContainer = GetNode<Control>("%RolesVBox");
			_statusLabel = GetNode<Label>("%StatusLabel");
			_saveButton = GetNode<Button>("%SaveButton");

			CurrentRoleAssignments = RoleAssignStorage.LoadFromFile();
			EnsureAllRoleRows();
			ApplyAssignmentsToSliders(CurrentRoleAssignments);
			UpdateAllValueLabels();

			if (_saveButton != null)
				_saveButton?.Pressed += OnSaveButtonPressed;

			_isReady = true;
		}

		/// <summary>
		/// MOD役職を1件登録（または更新）します。
		/// </summary>
		public void RegisterModRole(
			uint roleId,
			string displayName,
			ushort defaultCount = 0,
			int minValue = 0,
			int maxValue = 5)
		{
			int safeMin = minValue;
			int safeMax = Math.Max(minValue, maxValue);

			RoleAssignEntryDefinition def = new()
			{
				RoleId = roleId,
				DisplayName = string.IsNullOrWhiteSpace(displayName) ? roleId.ToString() : displayName,
				DefaultCount = defaultCount,
				MinValue = safeMin,
				MaxValue = safeMax,
				IsModRole = true
			};

			_modDefinitions[roleId] = def;

			if (!CurrentRoleAssignments.ContainsKey(roleId))
			{
				CurrentRoleAssignments[roleId] = (ushort)Math.Clamp(defaultCount, def.MinValue, def.MaxValue);
			}

			if (_isReady)
			{
				EnsureAllRoleRows();
				ApplyAssignmentsToSliders(CurrentRoleAssignments);
				UpdateAllValueLabels();
			}
		}

		/// <summary>
		/// MOD役職を一括登録します。
		/// </summary>
		public void SetModRoles(IEnumerable<RoleAssignEntryDefinition> modRoles)
		{
			if (modRoles == null)
				return;

			foreach (RoleAssignEntryDefinition role in modRoles)
			{
				if (role == null)
					continue;

				RegisterModRole(
					role.RoleId,
					role.DisplayName,
					role.DefaultCount,
					role.MinValue,
					role.MaxValue
				);
			}
		}

		/// <summary>
		/// 登録済みのMOD役職UI行をクリアします
		/// </summary>
		public void ClearModRoles()
		{
			List<uint> modKeys = [];
			foreach (KeyValuePair<uint, RoleSliderBinding> pair in _bindings)
			{
				if (pair.Value.Definition.IsModRole)
				{
					if (pair.Value.RowNode != null && IsInstanceValid(pair.Value.RowNode))
					{
						pair.Value.RowNode.QueueFree();
					}
					modKeys.Add(pair.Key);
				}
			}

			for (int i = modKeys.Count - 1; i >= 0; i--)
			{
				_bindings.Remove(modKeys[i]);
			}

			_modDefinitions.Clear();
			RebuildRowPositions();
		}

		/// <summary>
		/// 指定した役職スライダーの最小値・最大値・現在値を外部から更新します。
		/// </summary>
		public void SetRoleRange(uint roleId, int minValue, int maxValue, int? value = null)
		{
			int safeMax = Math.Max(minValue, maxValue);

			if (_modDefinitions.TryGetValue(roleId, out RoleAssignEntryDefinition modDef))
			{
				_modDefinitions[roleId] = new()
				{
					RoleId = modDef.RoleId,
					DisplayName = modDef.DisplayName,
					DefaultCount = modDef.DefaultCount,
					MinValue = minValue,
					MaxValue = safeMax,
					IsModRole = modDef.IsModRole
				};
			}

			if (!_bindings.TryGetValue(roleId, out RoleSliderBinding binding) || binding.Slider == null)
				return;

			RoleAssignEntryDefinition oldDef = binding.Definition;
			_bindings[roleId] = new()
			{
				Definition = new()
				{
					RoleId = oldDef.RoleId,
					DisplayName = oldDef.DisplayName,
					DefaultCount = oldDef.DefaultCount,
					MinValue = minValue,
					MaxValue = safeMax,
					IsModRole = oldDef.IsModRole
				},
				Slider = binding.Slider,
				ValueLabel = binding.ValueLabel,
				RowNode = binding.RowNode
			};

			binding.Slider.MinValue = minValue;
			binding.Slider.MaxValue = safeMax;

			int targetValue = value ?? (int)Math.Round(binding.Slider.Value);
			binding.Slider.Value = Math.Clamp(targetValue, minValue, safeMax);
			UpdateAllValueLabels();
		}

		private void EnsureAllRoleRows()
		{
			if (_rolesContainer == null)
				return;

			int rowIndex = 0;

			foreach (RoleAssignEntryDefinition def in _defaultDefinitions)
			{
				EnsureSingleRoleRow(def, rowIndex++);
			}

			foreach (RoleAssignEntryDefinition def in _modDefinitions.Values)
			{
				EnsureSingleRoleRow(def, rowIndex++);
			}
		}

		private void EnsureSingleRoleRow(RoleAssignEntryDefinition def, int rowIndex)
		{
			if (_bindings.TryGetValue(def.RoleId, out RoleSliderBinding existing) &&
				existing.Slider != null &&
				IsInstanceValid(existing.Slider))
			{
				existing.Slider.MinValue = def.MinValue;
				existing.Slider.MaxValue = def.MaxValue;
				SetRowVerticalOffset(existing.RowNode as Control, rowIndex);
				return;
			}

			CreatedModRoleRow created = _roleAssignSliderFactory.CreateModRoleRow(def, rowIndex);
			RoleAssignSliderFactory.ApplyOreSliderConfig(created.Slider);
			_rolesContainer.AddChild(created.RowNode);
			created.Slider.ValueChanged += OnSliderValueChanged;

			_bindings[def.RoleId] = new()
			{
				Definition = def,
				Slider = created.Slider,
				ValueLabel = created.ValueLabel,
				RowNode = created.RowNode
			};
		}

		private void RebuildRowPositions()
		{
			int rowIndex = 0;
			foreach (RoleAssignEntryDefinition def in _defaultDefinitions)
			{
				if (_bindings.TryGetValue(def.RoleId, out RoleSliderBinding binding))
				{
					SetRowVerticalOffset(binding.RowNode as Control, rowIndex++);
				}
			}

			foreach (RoleAssignEntryDefinition def in _modDefinitions.Values)
			{
				if (_bindings.TryGetValue(def.RoleId, out RoleSliderBinding binding))
				{
					SetRowVerticalOffset(binding.RowNode as Control, rowIndex++);
				}
			}
		}

		private static void SetRowVerticalOffset(Control rowControl, int rowIndex)
		{
			if (rowControl == null || !IsInstanceValid(rowControl))
				return;

			const float rowHeight = 96.0f;
			const float rowSpacing = 16.0f;
			float topOffset = rowIndex * (rowHeight + rowSpacing);
			rowControl.OffsetTop = topOffset;
			rowControl.OffsetBottom = topOffset + rowHeight;
		}

		private void OnSliderValueChanged(double _)
		{
			UpdateAllValueLabels();
			if (_isReady && _statusLabel != null)
			{
				_statusLabel.Text = "未保存の変更があります";
			}
		}

		private void UpdateAllValueLabels()
		{
			foreach (RoleSliderBinding binding in _bindings.Values)
			{
				if (binding.Slider != null && binding.ValueLabel != null)
				{
					binding.ValueLabel.Text = ((int)Math.Round(binding.Slider.Value)).ToString();
				}
			}
		}

		private void ApplyAssignmentsToSliders(Dictionary<uint, ushort> assignments)
		{
			if (assignments == null)
				return;

			foreach (KeyValuePair<uint, RoleSliderBinding> pair in _bindings)
			{
				Godot.Range slider = pair.Value.Slider;
				if (slider == null)
					continue;

				if (assignments.TryGetValue(pair.Key, out ushort count))
				{
					slider.Value = Math.Clamp(count, (int)slider.MinValue, (int)slider.MaxValue);
				}
				else
				{
					slider.Value = Math.Clamp(pair.Value.Definition.DefaultCount, (int)slider.MinValue, (int)slider.MaxValue);
				}
			}
		}

		private Dictionary<uint, ushort> ReadAssignmentsFromSliders()
		{
			Dictionary<uint, ushort> result = CurrentRoleAssignments;

			foreach (KeyValuePair<uint, RoleSliderBinding> pair in _bindings)
			{
				if (pair.Value.Slider != null)
				{
					result[pair.Key] = (ushort)Math.Round(pair.Value.Slider.Value);
				}
			}

			return result;
		}

		private void OnSaveButtonPressed()
		{
			CurrentRoleAssignments = ReadAssignmentsFromSliders();
			bool ok = RoleAssignStorage.SaveToFile(CurrentRoleAssignments);

			if (_statusLabel != null)
			{
				_statusLabel?.Text = ok ? "保存しました。" : "保存に失敗しました。";
			}

			if (ok)
			{
				RealtimeLobbySender.LobbySendRoleAssign(CurrentRoleAssignments);
				OnRoleSettingsSaved?.Invoke(CurrentRoleAssignments);
			}

			CloseRequested?.Invoke();
			Visible = false;
			QueueFree();
		}
	}
}