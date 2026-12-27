import { origin } from "@origin/ci";

const linuxDeps = [
  "sudo apt-get update",
  "sudo DEBIAN_FRONTEND=noninteractive apt-get install -y cmake ninja-build g++ pkg-config libasound2-dev libjack-jackd2-dev ladspa-sdk libcurl4-openssl-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libxi-dev libwebkit2gtk-4.1-dev libegl-dev libglu1-mesa-dev mesa-common-dev",
].join(" && ");

const configure = [
  "cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DLOOPSHADE_BUILD_TESTS=ON",
].join(" && ");

origin({
  on: { pull_request: true, push: { branches: ["main"] } },
  jobs: {
    "linux-tests": {
      name: "Linux unit tests",
      inputs: ["CMakeLists.txt", "Source/**", "Tests/**", "Resources/**", "origin.ci.ts"],
      timeout: "45m",
      platform: { cpu: 4, memory: "8Gi", disk: "32Gi" },
      steps: [
        linuxDeps,
        configure,
        "cmake --build build --target LoopshadeTests --parallel 4",
        "./build/LoopshadeTests",
      ],
    },
    "linux-vst3": {
      name: "Linux VST3 build",
      inputs: ["CMakeLists.txt", "Source/**", "Resources/**", "origin.ci.ts"],
      timeout: "45m",
      platform: { cpu: 4, memory: "8Gi", disk: "32Gi" },
      steps: [
        linuxDeps,
        configure,
        "cmake --build build --target Loopshade_VST3 --parallel 4",
        "test -d build/Loopshade_artefacts/Release/VST3/Loopshade.vst3",
      ],
    },
  },
});
