#pragma once

#include <string>

namespace tutorial {

// 強いパスワードの条件:
// - 8文字以上
// - 英大文字を1文字以上含む
// - 英小文字を1文字以上含む
// - 数字を1文字以上含む
bool IsStrongPassword(const std::string& password);

// 重量(g)と速達フラグから送料(円)を計算する
// - weight_grams <= 0: std::invalid_argument
// - ~500g: 300円 / ~2000g: 600円 / それ以上: 1000円
// - 速達(is_express == true)は +400円
int CalculateShippingFee(int weight_grams, bool is_express);

}  // namespace tutorial
