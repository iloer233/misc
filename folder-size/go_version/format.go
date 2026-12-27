package main

import (
	"fmt"
	"math/big"
)

var units = [...]string{"B", "KB", "MB", "GB", "TB", "PB", "EB"}

// 1024 进制：字节显示整数，其余单位保留两位小数（四舍五入）。
// 文件大小是 int64，乘 100 可能溢出 uint64，所以用 big.Int 做整数运算。
func formatSize(bytes int64) string {
	if bytes < 1024 {
		return fmt.Sprintf("%d B", bytes)
	}

	u := uint64(bytes)
	unit := 0
	factor := uint64(1)
	for unit+1 < len(units) && u >= factor*1024 {
		factor *= 1024
		unit++
	}

	value := new(big.Int).SetUint64(u)
	value.Mul(value, big.NewInt(100))
	value.Add(value, new(big.Int).SetUint64(factor/2))
	value.Div(value, new(big.Int).SetUint64(factor))
	whole, frac := new(big.Int).QuoRem(value, big.NewInt(100), new(big.Int))
	return fmt.Sprintf("%s.%02d %s", whole.String(), frac.Int64(), units[unit])
}
