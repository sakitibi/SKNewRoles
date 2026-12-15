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
            if (targetNode == null || !GodotObject.IsInstanceValid(targetNode))
            {
                return string.Empty;
            }

            if (targetNode.HasMeta("user_id"))
            {
                string id = targetNode.GetMeta("user_id").AsString();
                if (!string.IsNullOrEmpty(id)) return id;
            }

            if (targetNode.HasMeta("player_id"))
            {
                string id = targetNode.GetMeta("player_id").AsString();
                if (!string.IsNullOrEmpty(id)) return id;
            }

            Variant userIdProp = targetNode.Get("UserId");
            if (userIdProp.VariantType == Variant.Type.String && !string.IsNullOrEmpty(userIdProp.AsString()))
            {
                return userIdProp.AsString();
            }

            if (targetNode.Name.ToString().StartsWith("RemotePlayer_"))
            {
                return targetNode.Name.ToString()["RemotePlayer_".Length..];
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