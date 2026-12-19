using Godot;
using System.Collections.Generic;

namespace SKNewRoles2.SNRSystem.OreUI
{
    public partial class OreUIButtonAnimation : Node2D
    {
        public Vector2 MouseEnteredScale = new(1.03f, 1.03f);
        public Vector2 MouseExitedScale = Vector2.One;
        public Vector2 ButtonDownScale = new(0.98f, 0.96f);
        public Vector2 ButtonUpScale = new(1.03f, 1.03f);

        public float PressDownOffsetY = 3.0f;
        public float MouseEnteredDuration = 0.05f;
        public float MouseExitedDuration = 0.06f;
        public float ButtonDownDuration = 0.03f;
        public float ButtonUpDuration = 0.05f;

        private sealed class ButtonBinding
        {
            public Button Button;
            public Vector2 BasePosition;
            public System.Action OnMouseEntered;
            public System.Action OnMouseExited;
            public System.Action OnButtonDown;
            public System.Action OnButtonUp;
            public Tween ActiveTween;
        }

        private readonly List<ButtonBinding> _bindings = [];

        public void SetupButtonAnimation(Button button)
        {
            if (button == null || !IsInstanceValid(button)) return;

            button.PivotOffset = button.Size / 2;

            ButtonBinding binding = new()
            {
                Button = button,
                BasePosition = button.Position
            };

            binding.OnMouseEntered = () => AnimateButton(
                binding,
                MouseEnteredScale,
                binding.BasePosition,
                MouseEnteredDuration,
                Tween.TransitionType.Quad,
                Tween.EaseType.Out
            );

            binding.OnMouseExited = () => AnimateButton(
                binding,
                MouseExitedScale,
                binding.BasePosition,
                MouseExitedDuration,
                Tween.TransitionType.Quad,
                Tween.EaseType.Out
            );

            binding.OnButtonDown = () => AnimateButton(
                binding,
                ButtonDownScale,
                binding.BasePosition + new Vector2(0f, PressDownOffsetY),
                ButtonDownDuration,
                Tween.TransitionType.Cubic,
                Tween.EaseType.Out
            );

            binding.OnButtonUp = () =>
            {
                Vector2 targetScale = button.IsHovered() ? MouseEnteredScale : MouseExitedScale;
                AnimateButton(
                    binding,
                    targetScale,
                    binding.BasePosition,
                    ButtonUpDuration,
                    Tween.TransitionType.Back,
                    Tween.EaseType.Out
                );
            };

            button.MouseEntered += binding.OnMouseEntered;
            button.MouseExited += binding.OnMouseExited;
            button.ButtonDown += binding.OnButtonDown;
            button.ButtonUp += binding.OnButtonUp;

            _bindings.Add(binding);
        }

        private void AnimateButton(
            ButtonBinding binding,
            Vector2 targetScale,
            Vector2 targetPosition,
            double duration,
            Tween.TransitionType transType,
            Tween.EaseType easeType)
        {
            if (!IsInsideTree() || binding?.Button == null || !IsInstanceValid(binding.Button))
            {
                return;
            }

            if (binding.ActiveTween != null && binding.ActiveTween.IsValid())
            {
                binding.ActiveTween.Kill();
            }

            Tween tween = CreateTween()
                .SetParallel(true)
                .SetTrans(transType)
                .SetEase(easeType);

            tween.TweenProperty(binding.Button, "scale", targetScale, duration);
            tween.TweenProperty(binding.Button, "position", targetPosition, duration);
            binding.ActiveTween = tween;
        }

        public override void _ExitTree()
        {
            foreach (ButtonBinding binding in _bindings)
            {
                if (binding.ActiveTween != null && binding.ActiveTween.IsValid())
                {
                    binding.ActiveTween.Kill();
                }

                if (binding.Button != null && IsInstanceValid(binding.Button))
                {
                    binding.Button.MouseEntered -= binding.OnMouseEntered;
                    binding.Button.MouseExited -= binding.OnMouseExited;
                    binding.Button.ButtonDown -= binding.OnButtonDown;
                    binding.Button.ButtonUp -= binding.OnButtonUp;
                }
            }

            _bindings.Clear();
            base._ExitTree();
        }
    }
}