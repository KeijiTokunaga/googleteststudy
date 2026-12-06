# Lesson 6: Apple Container & `systemd` サービス連携

- 関連ファイル: [Dockerfile](../Dockerfile), [.dockerignore](../.dockerignore), [CMakeLists.txt](../CMakeLists.txt), [services/](../services), [scripts/service_ctl.sh](../scripts/service_ctl.sh)

## 1. コンテナ内でのマルチステージビルド

```text
1. builder : テスト対象・モック・VTS 群をコンパイル
2. test    : ctest が自動で mock_driver_service と device_bridge_service を起動 -> 全 VTS テスト実行 -> 停止
3. runtime : テスト合格済みの本番ターゲット (device_bridge_service) のみコピー
             ※ GoogleTest・VTS・mock_driver_service・コンパイラは一切含まない
```

```bash
container build --cpus 4 --memory 4g --target test -t gtest-tutorial-test .
container run --rm gtest-tutorial-test

container build --cpus 4 --memory 4g -t gtest-tutorial-app .
container image ls --verbose
```

## 2. Linux (`systemd`) 実機・VM でサービスファイルとして起動する場合

[services/](../services) には 3 つのロールに対応する `.service` ファイルだけを用意しています。

- [services/mock-driver.service](../services/mock-driver.service)
- [services/device-bridge.service](../services/device-bridge.service)（`Requires=mock-driver.service`）
- [services/vts-runner.service](../services/vts-runner.service)（`Type=oneshot` で VTS 実行）

```bash
sudo cp build/device_bridge_service build/mock_driver_service build/vts04_service_mock /usr/local/bin/
sudo cp services/*.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl start device-bridge.service
sudo systemctl start vts-runner.service
```
