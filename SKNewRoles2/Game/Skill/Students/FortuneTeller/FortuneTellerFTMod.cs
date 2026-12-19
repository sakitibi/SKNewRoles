using System.Collections.Generic;
using Godot;
using SKNewRoles2.Game.UI;

namespace SKNewRoles2.Game.Skill.Students.FortuneTeller
{
    public partial class FortuneTellerFTMod(FortuneTellerFT fortuneTellerFT, ChatUI chatUI)
    {
        public void ConfigureModSettings(
            Godot.Collections.Dictionary displayConfig = null,
            int[] werewolfRoleIds = null,
            int[] werewolfFactionIds = null,
            Godot.Collections.Dictionary customSideKeys = null,
            Godot.Collections.Dictionary customLabels = null)
        {
            Node skillCpp = fortuneTellerFT.GetOrFindSkillCppNode();
            if (skillCpp == null || !GodotObject.IsInstanceValid(skillCpp)) return;

            if (displayConfig != null && displayConfig.Count > 0)
            {
                skillCpp.Call("set_display_config", displayConfig);
            }

            if (werewolfRoleIds != null || werewolfFactionIds != null)
            {
                skillCpp.Call(
                    "set_werewolf_ids",
                    werewolfRoleIds ?? [],
                    werewolfFactionIds ?? []
                );
            }

            if (customSideKeys != null)
            {
                foreach (KeyValuePair<Variant, Variant> kv in customSideKeys)
                {
                    skillCpp.Call("set_custom_side_key", kv.Key.AsString(), kv.Value.AsString());
                }
            }

            if (customLabels != null)
            {
                foreach (KeyValuePair<Variant, Variant> kv in customLabels)
                {
                    skillCpp.Call("set_custom_side_label", kv.Key.AsString(), kv.Value.AsString());
                }
            }
        }

        internal void NotifyFortuneResult(Godot.Collections.Dictionary evalResult)
        {
            string targetUserId = evalResult.ContainsKey("target_user_id")
                ? evalResult["target_user_id"].AsString()
                : string.Empty;
            string summary = evalResult.ContainsKey("summary")
                ? evalResult["summary"].AsString()
                : targetUserId;
            string sideLabel = evalResult.ContainsKey("side_label")
                ? evalResult["side_label"].AsString()
                : string.Empty;
            string sideKey = evalResult.ContainsKey("side_key")
                ? evalResult["side_key"].AsString()
                : string.Empty;
            bool isWerewolfSide = evalResult.ContainsKey("is_werewolf_side") &&
                evalResult["is_werewolf_side"].AsBool();

            string textColor = isWerewolfSide ? ColorHex.ColorHexDic["§c"] : ColorHex.ColorHexDic["§a"];

            chatUI.AppendChatMessage("", summary, "faction", textColor);
            
            GD.Print($"🔮 [FortuneTellerFT] 占い完了: {summary} (key={sideKey}, label={sideLabel}, wolf={isWerewolfSide})");
        }
    }
}