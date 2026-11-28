//
// Created by Albus on 2026/9/18.
//

#ifndef SCHEME_PRO_FRAME_H
#define SCHEME_PRO_FRAME_H
/**
 * @brief The Frame class represents the frame structure in a Scheme interpreter.
 * Frames are used to store variable bindings and manage the environment during evaluation.
 */
#include<memory>
#include<unordered_map>
#include<vector>
namespace scheme{
    class Frame{
        std::weak_ptr<Frame> parent;
        std::vector<Frame> children;


    };
};
#endif //SCHEME_PRO_FRAME_H
