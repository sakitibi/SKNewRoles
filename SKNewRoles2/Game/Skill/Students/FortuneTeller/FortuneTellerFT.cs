using Godot;
using System.Threading.Tasks;

namespace SKNewRoles2.Game.Skill.Students.FortuneTeller
{
    public class FortuneTellerFT(MainGameScene scene)
    {
        public async Task UseSkill(Node user)
        {
            if (user == null || !GodotObject.IsInstanceValid(user)) return;

            // TODO: 占い師スキル使用処理
        }
    }
}