using Godot;

namespace SKNewRoles2.SNRSystem.OreUI
{
    public enum OreUiButtonVariant
    {
        Primary,
        Destructive,
        Secondary
    }

    public static class OreUiThemeHelper
    {
        private static readonly Color BorderDark = new(0.118f, 0.118f, 0.122f, 1f);
        private static readonly Color BorderHoverWhite = new(1f, 1f, 1f, 1f);
        private static readonly Color DisabledBg = new(0.282f, 0.286f, 0.290f, 1f);
        private static readonly Color DisabledFont = new(0.55f, 0.55f, 0.56f, 1f);

        // LineEdit用カラー
        private static readonly Color LineEditNormalBg = new(0.149f, 0.153f, 0.161f, 1f);
        private static readonly Color LineEditFocusBg = new(0.180f, 0.184f, 0.196f, 1f);
        private static readonly Color LineEditReadOnlyBg = new(0.110f, 0.114f, 0.120f, 1f);
        private static readonly Color LineEditPlaceholderFont = new(0.58f, 0.60f, 0.63f, 1f);
        private static readonly Color LineEditSelectionColor = new(0.235f, 0.522f, 0.153f, 0.55f);
        // Panel用カラー
        private static readonly Color PanelBg = new(0.165f, 0.169f, 0.176f, 0.96f);

        public static void ApplyOreUiTheme(Button button, OreUiButtonVariant variant = OreUiButtonVariant.Primary)
        {
            if (button == null || !GodotObject.IsInstanceValid(button))
            {
                return;
            }

            (Color normalBg, Color hoverBg, Color pressedBg, Color pressedFont) = variant switch
            {
                OreUiButtonVariant.Destructive => (
                    new Color(0.761f, 0.169f, 0.169f, 1f),
                    new Color(0.863f, 0.247f, 0.247f, 1f),
                    new Color(0.549f, 0.110f, 0.110f, 1f),
                    new Color(0.95f, 0.88f, 0.88f, 1f)
                ),
                OreUiButtonVariant.Secondary => (
                    new Color(0.32f, 0.33f, 0.35f, 1f),
                    new Color(0.41f, 0.42f, 0.45f, 1f),
                    new Color(0.23f, 0.24f, 0.26f, 1f),
                    new Color(0.92f, 0.92f, 0.94f, 1f)
                ),
                _ => (
                    new Color(0.235f, 0.522f, 0.153f, 1f),
                    new Color(0.290f, 0.612f, 0.192f, 1f),
                    new Color(0.165f, 0.392f, 0.106f, 1f),
                    new Color(0.90f, 0.96f, 0.88f, 1f)
                )
            };

            StyleBoxFlat normalStyle = CreateOreUiStyleBox(
                bgColor: normalBg,
                borderColor: BorderDark,
                bottomBorderWidth: 8,
                contentMarginTop: 0f,
                contentMarginBottom: 6f
            );

            StyleBoxFlat hoverStyle = CreateOreUiStyleBox(
                bgColor: hoverBg,
                borderColor: BorderHoverWhite,
                bottomBorderWidth: 8,
                contentMarginTop: 0f,
                contentMarginBottom: 6f
            );

            StyleBoxFlat pressedStyle = CreateOreUiStyleBox(
                bgColor: pressedBg,
                borderColor: BorderDark,
                bottomBorderWidth: 4,
                contentMarginTop: 4f,
                contentMarginBottom: 2f
            );

            StyleBoxFlat disabledStyle = CreateOreUiStyleBox(
                bgColor: DisabledBg,
                borderColor: BorderDark,
                bottomBorderWidth: 4,
                contentMarginTop: 2f,
                contentMarginBottom: 2f
            );

            StyleBoxFlat focusStyle = (StyleBoxFlat)hoverStyle.Duplicate();

            button.AddThemeStyleboxOverride("normal", normalStyle);
            button.AddThemeStyleboxOverride("hover", hoverStyle);
            button.AddThemeStyleboxOverride("pressed", pressedStyle);
            button.AddThemeStyleboxOverride("disabled", disabledStyle);
            button.AddThemeStyleboxOverride("focus", focusStyle);

            button.AddThemeColorOverride("font_color", Colors.White);
            button.AddThemeColorOverride("font_hover_color", Colors.White);
            button.AddThemeColorOverride("font_pressed_color", pressedFont);
            button.AddThemeColorOverride("font_disabled_color", DisabledFont);
            button.AddThemeColorOverride("font_focus_color", Colors.White);
        }

        public static void ApplyOreUiThemeInput(LineEdit lineEdit)
        {
            if (lineEdit == null || !GodotObject.IsInstanceValid(lineEdit))
            {
                return;
            }

            StyleBoxFlat normalStyle = CreateLineEditStyleBox(
                bgColor: LineEditNormalBg,
                borderColor: BorderDark
            );

            StyleBoxFlat focusStyle = CreateLineEditStyleBox(
                bgColor: LineEditFocusBg,
                borderColor: BorderHoverWhite
            );

            StyleBoxFlat readOnlyStyle = CreateLineEditStyleBox(
                bgColor: LineEditReadOnlyBg,
                borderColor: BorderDark
            );

            lineEdit.AddThemeStyleboxOverride("normal", normalStyle);
            lineEdit.AddThemeStyleboxOverride("focus", focusStyle);
            lineEdit.AddThemeStyleboxOverride("read_only", readOnlyStyle);

            lineEdit.AddThemeColorOverride("font_color", Colors.White);
            lineEdit.AddThemeColorOverride("font_placeholder_color", LineEditPlaceholderFont);
            lineEdit.AddThemeColorOverride("font_uneditable_color", DisabledFont);
            lineEdit.AddThemeColorOverride("selection_color", LineEditSelectionColor);
        }

        public static void ApplyOreUiThemePanel(Panel panel)
        {
            if (panel == null || !GodotObject.IsInstanceValid(panel))
            {
                return;
            }

            StyleBoxFlat panelStyle = new()
            {
                BgColor = PanelBg,
                BorderWidthLeft = 3,
                BorderWidthTop = 3,
                BorderWidthRight = 3,
                BorderWidthBottom = 6,
                BorderColor = BorderDark,
                AntiAliasing = false,
                ContentMarginLeft = 16f,
                ContentMarginRight = 16f,
                ContentMarginTop = 16f,
                ContentMarginBottom = 16f
            };

            panel.AddThemeStyleboxOverride("panel", panelStyle);
        }

        private static StyleBoxFlat CreateOreUiStyleBox(
            Color bgColor,
            Color borderColor,
            int bottomBorderWidth,
            float contentMarginTop,
            float contentMarginBottom)
        {
            return new StyleBoxFlat
            {
                BgColor = bgColor,
                BorderWidthLeft = 3,
                BorderWidthTop = 3,
                BorderWidthRight = 3,
                BorderWidthBottom = bottomBorderWidth,
                BorderColor = borderColor,
                AntiAliasing = false,
                ContentMarginTop = contentMarginTop,
                ContentMarginBottom = contentMarginBottom
            };
        }

        private static StyleBoxFlat CreateLineEditStyleBox(Color bgColor, Color borderColor)
        {
            return new StyleBoxFlat
            {
                BgColor = bgColor,
                BorderWidthLeft = 3,
                BorderWidthTop = 3,
                BorderWidthRight = 3,
                BorderWidthBottom = 3,
                BorderColor = borderColor,
                AntiAliasing = false,
                ContentMarginLeft = 10f,
                ContentMarginRight = 10f,
                ContentMarginTop = 6f,
                ContentMarginBottom = 6f
            };
        }
    }
}