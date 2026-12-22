using Godot;
using System;

namespace SKNewRoles2.Lobby.UI
{
	public sealed class CreatedModRoleRow
	{
		public Control RowNode { get; init; }
		public Godot.Range Slider { get; init; }
		public Label ValueLabel { get; init; }
	}

	public class RoleAssignSliderFactory
	{
		private FontFile _boldFont = GD.Load<FontFile>("res:///Fonts/UDDigiKyokashoProN-Bold.ttf");
		public CreatedModRoleRow CreateModRoleRow(RoleAssignEntryDefinition def, int rowIndex = 0)
		{
			const float rowHeight = 96.0f;
			const float rowSpacing = 16.0f;
			float topOffset = rowIndex * (rowHeight + rowSpacing);

			Panel row = new()
			{
				Name = $"RoleRow_{def.RoleId}",
				CustomMinimumSize = new(0, rowHeight),
				AnchorLeft = 0.0f,
				AnchorTop = 0.0f,
				AnchorRight = 1.0f,
				AnchorBottom = 0.0f,
				OffsetLeft = 0.0f,
				OffsetTop = topOffset,
				OffsetRight = 0.0f,
				OffsetBottom = topOffset + rowHeight,
				GrowHorizontal = Control.GrowDirection.Both
			};

			StyleBoxFlat rowCardStyle = new()
			{
				ContentMarginLeft = 18.0f,
				ContentMarginTop = 14.0f,
				ContentMarginRight = 18.0f,
				ContentMarginBottom = 14.0f,
				BgColor = new(0.15f, 0.17f, 0.205f, 0.92f),
				BorderWidthLeft = 1,
				BorderWidthTop = 1,
				BorderWidthRight = 1,
				BorderWidthBottom = 1,
				BorderColor = new(0.23f, 0.265f, 0.325f, 1.0f)
			};
			row.AddThemeStyleboxOverride("panel", rowCardStyle);

			Control inner = new()
			{
				Name = "RowInner",
				AnchorLeft = 0.0f,
				AnchorTop = 0.0f,
				AnchorRight = 1.0f,
				AnchorBottom = 1.0f,
				OffsetLeft = 14.0f,
				OffsetTop = 10.0f,
				OffsetRight = -14.0f,
				OffsetBottom = -10.0f,
				GrowHorizontal = Control.GrowDirection.Both,
				GrowVertical = Control.GrowDirection.Both
			};

			Label nameLabel = new()
			{
				Name = $"RoleNameLabel_{def.RoleId}",
				Text = def.DisplayName,
				CustomMinimumSize = new(260, 0),
				AnchorLeft = 0.0f,
				AnchorTop = 0.0f,
				AnchorRight = 0.0f,
				AnchorBottom = 1.0f,
				OffsetLeft = 0.0f,
				OffsetTop = 0.0f,
				OffsetRight = 260.0f,
				OffsetBottom = 0.0f,
				GrowVertical = Control.GrowDirection.Both,
				VerticalAlignment = VerticalAlignment.Center
			};
			nameLabel.AddThemeColorOverride("font_color", new(0.92f, 0.94f, 0.97f, 1.0f));
			nameLabel.AddThemeFontSizeOverride("font_size", 26);
			nameLabel.AddThemeFontOverride("font", _boldFont);

			Godot.Range slider = ClassDB.Instantiate("OreUISlider").As<Godot.Range>();
			if (slider == null)
			{
				GD.PushWarning($"OreUISlider の生成に失敗したため HSlider にフォールバックします (RoleId={def.RoleId})");
				slider = new();
			}

			slider.Name = $"RoleSlider_{def.RoleId}";
			slider.MinValue = def.MinValue;
			slider.MaxValue = def.MaxValue;
			slider.Step = 1.0;
			slider.Value = Math.Clamp(def.DefaultCount, def.MinValue, def.MaxValue);
			slider.AnchorLeft = 0.0f;
			slider.AnchorTop = 0.5f;
			slider.AnchorRight = 1.0f;
			slider.AnchorBottom = 0.5f;
			slider.OffsetLeft = 280.0f;
			slider.OffsetTop = -22.0f;
			slider.OffsetRight = -72.0f;
			slider.OffsetBottom = 22.0f;
			slider.GrowHorizontal = Control.GrowDirection.Both;
			slider.GrowVertical = Control.GrowDirection.Both;

			ApplyOreSliderConfig(slider);

			Label valueLabel = new()
			{
				Name = $"RoleValueLabel_{def.RoleId}",
				Text = ((int)slider.Value).ToString(),
				CustomMinimumSize = new(56, 0),
				AnchorLeft = 1.0f,
				AnchorTop = 0.0f,
				AnchorRight = 1.0f,
				AnchorBottom = 1.0f,
				OffsetLeft = -56.0f,
				OffsetTop = 0.0f,
				OffsetRight = 0.0f,
				OffsetBottom = 0.0f,
				GrowHorizontal = Control.GrowDirection.Begin,
				GrowVertical = Control.GrowDirection.Both,
				HorizontalAlignment = HorizontalAlignment.Right,
				VerticalAlignment = VerticalAlignment.Center
			};
			valueLabel.AddThemeColorOverride("font_color", new(0.55f, 0.92f, 0.68f, 1.0f));
			valueLabel.AddThemeFontSizeOverride("font_size", 28);
			valueLabel.AddThemeFontOverride("font", _boldFont);

			inner.AddChild(nameLabel);
			inner.AddChild(slider);
			inner.AddChild(valueLabel);
			row.AddChild(inner);

			return new()
			{
				RowNode = row,
				Slider = slider,
				ValueLabel = valueLabel
			};
		}

		public static void ApplyOreSliderConfig(
			Godot.Range slider,
			float trackHeight = 20.0f,
			float grabberWidth = 18.0f,
			float grabberHeight = 36.0f,
			float borderWidth = 2.0f)
		{
			if (slider == null || !GodotObject.IsInstanceValid(slider))
				return;

			if (slider.GetClass() == "OreUISlider" || slider.HasMethod("set_track_height"))
			{
				slider.Set("track_height", trackHeight);
				slider.Set("grabber_width", grabberWidth);
				slider.Set("grabber_height", grabberHeight);
				slider.Set("border_width", borderWidth);
			}
		}
	}
}