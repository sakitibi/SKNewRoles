using Godot;
using System.Collections.Generic;

namespace SKNewRoles2.SNRSystem
{
    public partial class ButtonAnimation : Node2D
    {
        public Vector2 MouseEnteredScale = new(1.08f, 1.08f);
        public Vector2 MouseExitedScale = Vector2.One;
        public Vector2 ButtonDownScale = new(0.95f, 0.95f);
        public Vector2 ButtonUpScale = new(1.08f, 1.08f);
        public float MouseEnteredDuration = 0.1f;
        public float MouseExitedDuration = 0.1f;
        public float ButtonDownDuration = 0.05f;
        public float ButtonUpDuration = 0.05f;

        private sealed class ButtonBinding
        {
            public Button Button;
            public System.Action OnMouseEntered;
            public System.Action OnMouseExited;
            public System.Action OnButtonDown;
            public System.Action OnButtonUp;
            public Tween ActiveTween;
        }

        private readonly List<ButtonBinding> _bindings = [];

        public void SetupButtonAnimation(Button button)
        {
            if (button == null || !GodotObject.IsInstanceValid(button)) return;

            button.PivotOffset = button.Size / 2;

            ButtonBinding binding = new() { Button = button };
            binding.OnMouseEntered = () => AnimateScale(binding, MouseEnteredScale, MouseEnteredDuration);
            binding.OnMouseExited = () => AnimateScale(binding, MouseExitedScale, MouseExitedDuration);
            binding.OnButtonDown = () => AnimateScale(binding, ButtonDownScale, ButtonDownDuration);
            binding.OnButtonUp = () => AnimateScale(binding, ButtonUpScale, ButtonUpDuration);

            button.MouseEntered += binding.OnMouseEntered;
            button.MouseExited += binding.OnMouseExited;
            button.ButtonDown += binding.OnButtonDown;
            button.ButtonUp += binding.OnButtonUp;

            _bindings.Add(binding);
        }

        private void AnimateScale(ButtonBinding binding, Vector2 targetScale, double duration)
        {
            if (!IsInsideTree() || binding?.Button == null || !GodotObject.IsInstanceValid(binding.Button))
            {
                return;
            }

            if (binding.ActiveTween != null && binding.ActiveTween.IsValid())
            {
                binding.ActiveTween.Kill();
            }

            Tween tween = CreateTween()
                .SetTrans(Tween.TransitionType.Sine)
                .SetEase(Tween.EaseType.Out);
            tween.TweenProperty(binding.Button, "scale", targetScale, duration);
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

                if (binding.Button != null && GodotObject.IsInstanceValid(binding.Button))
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