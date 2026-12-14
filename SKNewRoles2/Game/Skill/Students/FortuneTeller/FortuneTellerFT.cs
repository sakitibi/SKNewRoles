using System.Collections.Generic;
using System.Threading.Tasks;
using Godot;

namespace SKNewRoles2.Game.Skill.Students.FortuneTeller
{
    public partial class FortuneTellerFT(MainGameScene scene)
    {
        private FortuneTellerFTTargeting _fortuneTellerFTTargeting;
        private FortuneTellerFTMod _fortuneTellerFTMod;
        private Node _cachedSkillCpp;

        private const float MaxDetectDistance = 5.0f;
        private const float MinDot = 0.3f;

        public async Task UseSkill(Node user)
        {
            if (scene == null || !GodotObject.IsInstanceValid(scene)) return;
            if (user == null || !GodotObject.IsInstanceValid(user)) return;

            if (_fortuneTellerFTTargeting == null)
            {
                _fortuneTellerFTTargeting ??= new(scene);
            }

            if (_fortuneTellerFTMod == null)
            {
                _fortuneTellerFTMod ??= new(this);
            }

            if (user is not Node3D user3D)
            {
                GD.PrintErr("⚠️ [FortuneTellerFT] 使用者ノードが Node3D ではありません。");
                return;
            }

            Node skillCpp = GetOrFindSkillCppNode();
            if (skillCpp == null || !GodotObject.IsInstanceValid(skillCpp))
            {
                GD.PrintErr("⚠️ [FortuneTellerFT] FortuneTellerFTSkill (C++) ノードが見つかりません。");
                return;
            }

            List<Node> candidateNodes = [];
            List<Vector3> candidatePositions = [];
            _fortuneTellerFTTargeting.CollectCandidates(user3D, candidateNodes, candidatePositions);

            if (candidateNodes.Count == 0)
            {
                GD.Print("🔮 [FortuneTellerFT] 占える対象プレイヤーが見つかりません。");
                return;
            }

            Vector3[] posArray = [.. candidatePositions];
            Vector3 forward = -user3D.GlobalTransform.Basis.Z;

            int bestIndex = skillCpp.Call(
                "find_best_target_index",
                user3D.GlobalPosition,
                forward,
                posArray,
                MaxDetectDistance,
                MinDot
            ).AsInt32();

            if (bestIndex < 0 || bestIndex >= candidateNodes.Count)
            {
                GD.Print("🔮 [FortuneTellerFT] 射程・視線内に占える対象がいません。");
                return;
            }

            Node targetNode = candidateNodes[bestIndex];
            if (targetNode == null || !GodotObject.IsInstanceValid(targetNode))
            {
                GD.PrintErr("⚠️ [FortuneTellerFT] 選択された対象ノードが無効です。");
                return;
            }

            string targetUserId = FortuneTellerFTTargeting.ExtractUserId(targetNode);
            if (string.IsNullOrEmpty(targetUserId))
            {
                GD.PrintErr("⚠️ [FortuneTellerFT] 対象プレイヤーの UserId を取得できませんでした。");
                return;
            }

            await Task.Yield();
            if (!GodotObject.IsInstanceValid(scene) ||
                !GodotObject.IsInstanceValid(user) ||
                !GodotObject.IsInstanceValid(targetNode))
            {
                return;
            }

            if (!_fortuneTellerFTTargeting.TryGetTargetRoleInfo(targetUserId, out uint roleId, out uint factionId))
            {
                GD.PrintErr($"⚠️ [FortuneTellerFT] 対象 ({targetUserId}) の役職情報を取得できませんでした。");
                return;
            }

            Godot.Collections.Dictionary evalResult = skillCpp.Call(
                "evaluate_fortune",
                targetUserId,
                roleId,
                factionId
            ).AsGodotDictionary();

            _fortuneTellerFTMod.NotifyFortuneResult(evalResult);
        }

        internal Node GetOrFindSkillCppNode()
        {
            if (_cachedSkillCpp != null && GodotObject.IsInstanceValid(_cachedSkillCpp))
            {
                return _cachedSkillCpp;
            }

            Node found = scene.GetNodeOrNull<Node>("FortuneTellerFTSkill")
                ?? scene.GetNodeOrNull<Node>("FortuneTellerSkill");

            if (found == null && scene.GetTree() != null)
            {
                found = scene.GetTree().Root.FindChild("FortuneTellerFTSkill", recursive: true, owned: false)
                    ?? scene.GetTree().Root.FindChild("FortuneTellerSkill", recursive: true, owned: false);
            }

            _cachedSkillCpp = found;
            return _cachedSkillCpp;
        }
    }
}