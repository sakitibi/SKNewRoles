using Godot;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;

namespace SKNewRoles2.Game
{
    public static class CustomModLogic
    {
        internal static async Task RunCustomModLogic(List<Func<Task>> CustomModLogicAsyncs)
        {
            if (CustomModLogicAsyncs != null && CustomModLogicAsyncs.Count > 0)
            {
                for (int i = 0; i < CustomModLogicAsyncs.Count; i++)
                {
                    try
                    {
                        if (CustomModLogicAsyncs[i] != null)
                        {
                            await CustomModLogicAsyncs[i].Invoke();
                        }
                    }
                    catch (Exception ex)
                    {
                        GD.PrintErr($"⚠️ [ModLoader] カスタムMOD処理の実行中に例外が発生しました: {ex.Message}");
                    }
                }
            }
        }
    }
}