# Lesson 6: Apple Container & `systemd` サービス連携

- 関連ファイル: [Dockerfile](../Dockerfile), [.dockerignore](../.dockerignore), [CMakeLists.txt](../CMakeLists.txt), [services/](../services), [scripts/service_ctl.sh](../scripts/service_ctl.sh)

## 1. コンテナ内でのマルチステージビルド

[Dockerfile](../Dockerfile) は次の 3 ステージで構成されています。

```text
1. builder : 独立ターゲットバイナリ 4 本と VTS テスト群をすべてコンパイル
2. test    : ctest が自動で常駐サービスを起動 -> 全 VTS テスト実行 -> サービス停止
3. runtime : テスト合格済みの本番バイナリ 3 本 (calc_cli_app, account_service, device_bridge_service) のみコピー
             ※ GoogleTest・VTS・mock_driver_service・コンパイラは一切含まない
```

```bash
# 1. 初回のみ Apple Container サービス起動
container system start --enable-kernel-install

# 2. テスト用イメージをビルド & 全 VTS テスト実行
container build --cpus 4 --memory 4g --target test -t gtest-tutorial-test .
container run --rm gtest-tutorial-test

# 3. 本番用軽量イメージをビルド & 実行
container build --cpus 4 --memory 4g -t gtest-tutorial-app .
container run --rm gtest-tutorial-app

# 4. イメージサイズを比較
container image ls --verbose
```

## 2. Linux (`systemd`) 実機・VM でサービスファイルとして起動する場合

[services/](../services) に `systemd` 用ユニットファイルを同梱しています。

- [services/mock-driver.service](../services/mock-driver.service)
- [services/device-bridge.service](../services/device-bridge.service)（`Requires=mock-driver.service`）
- [services/account.service](../services/account.service)
- [services/vts-runner.service](../services/vts-runner.service)（`Type=oneshot` で VTS 実行）

```bash
sudo cp build/calc_cli_app build/account_service build/device_bridge_service \
        build/mock_driver_service build/vts04_service_mock /usr/local/bin/
sudo cp services/*.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl start device-bridge.service account.service
sudo systemctl start vts-runner.service
```

※同じ `Dockerfile` は Linux / CI 環境で `docker build` / `docker run` でもそのまま動作します。
