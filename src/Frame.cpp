//
// Created by Albus on 2026/9/18.
//
#include "Frame.h"
namespace Frame
{
    CompileEnv::CompileEnv(CompileEnv* pa,const std::vector<std::string>& local):parent(pa),local_vars(local){};
    std::pair<int, int> CompileEnv::resolve(const std::string& name)
    {
        int depth = 0;
        CompileEnv* env = this;
        while (env) {
            for (int i = 0; i < env->local_vars.size(); ++i) {
                if (env->local_vars[i] == name) return {depth, i};
            }
            env = env->parent;
            depth++;
        }
        return {-1, -1};
    }

}