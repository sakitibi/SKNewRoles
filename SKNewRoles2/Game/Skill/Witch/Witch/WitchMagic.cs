using System.Threading.Tasks;
using Godot;
using SKNewRoles2.Game.Player.Handler;

namespace SKNewRoles2.Game.Skill.Witch.Witch
{
	public class WitchMagic(MainGameScene scene, PlayerCombatSyncHandler playerCombatSyncHandler)
	{
		public async Task UseSkill(Node user)
		{
			if (user == null || !GodotObject.IsInstanceValid(user)) return;

			GodotObject cppWitchMagicObj = ClassDB.Instantiate("WitchMagic").AsGodotObject();
			if (cppWitchMagicObj is Node cppWitchMagicNode)
			{
				scene.AddChild(cppWitchMagicNode);

				CombatSyncProxy proxy = new(playerCombatSyncHandler);
				cppWitchMagicNode.Call("initialize", scene, proxy);
				cppWitchMagicNode.Call("use_skill", user);
				
				GD.Print("[WitchMagic] C++側 WitchMagic ノードを起動しました。");
			}
			else
			{
				GD.PrintErr("❌ [WitchMagic] C++側 WitchMagic クラスのインスタンス化に失敗しました。");
				cppWitchMagicObj?.Dispose();
			}
		}
	}
}