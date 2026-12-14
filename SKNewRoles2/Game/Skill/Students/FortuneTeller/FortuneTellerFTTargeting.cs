using System.Collections.Generic;
using Godot;

namespace SKNewRoles2.Game.Skill.Students.FortuneTeller
{
    public partial class FortuneTellerFTTargeting(MainGameScene scene)
    {
        internal void CollectCandidates(Node3D user3D, List<Node> outNodes, List<Vector3> outPositions)
        {
            SceneTree tree = scene.GetTree();
            if (tree == null) return;

            foreach (Node candidate in tree.GetNodesInGroup("remote_player"))
            {
                if (candidate == null || !GodotObject.IsInstanceValid(candidate) || candidate == user3D)
                    continue;
                if (candidate is not Node3D candidate3D)
                    continue;

                outNodes.Add(candidate);
                outPositions.Add(candidate3D.GlobalPosition);
            }
        }

        internal static string ExtractUserId(Node targetNode)
        {
            if (targetNode.HasMeta("user_id"))
            {
                return targetNode.GetMeta("user_id").AsString();
            }

            Variant userIdProp = targetNode.Get("UserId");
            if (userIdProp.VariantType == Variant.Type.String && !string.IsNullOrEmpty(userIdProp.AsString()))
            {
                return userIdProp.AsString();
            }

            return targetNode.Name;
        }

        internal bool TryGetTargetRoleInfo(string targetUserId, out uint roleId, out uint factionId)
        {
            roleId = 0;
            factionId = 0;

            if (string.IsNullOrEmpty(targetUserId) || scene == null || !GodotObject.IsInstanceValid(scene))
            {
                return false;
            }

            if (scene.AllPlayerRoles == null || !scene.AllPlayerRoles.TryGetValue(targetUserId, out roleId))
            {
                return false;
            }

            return true;
        }
    }
}