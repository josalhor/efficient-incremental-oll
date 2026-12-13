from pathlib import Path

from setuptools import Extension, setup

base_compile_args = [
    "-O3",
    "-DNDEBUG",
    "-std=c++17",
    "-DGlucose=OLLGlucose",
    "-fvisibility=hidden",
    "-ffunction-sections",
    "-fdata-sections",
    "-fno-semantic-interposition",
    "-fomit-frame-pointer",
    "-ffp-contract=fast",
    "-flto=auto",
]
base_link_args = [
    "-Wl,--gc-sections",
    "-s",
    "-flto=auto",
]

compile_args = list(base_compile_args)
link_args = list(base_link_args)

ext = Extension(
    name="incr_oll",
    sources=[
        "src/python/module.cc",
        "src/core/incr_oll.cc",
        "src/core/glucose_backend.cc",
        "third_party/glucose-syrup-4.1/core/Solver.cc",
        "third_party/glucose-syrup-4.1/utils/Options.cc",
        "third_party/glucose-syrup-4.1/utils/System.cc",
    ],
    include_dirs=[
        "include",
        "third_party/glucose-syrup-4.1",
        "third_party/cardenc",
    ],
    language="c++",
    extra_compile_args=compile_args,
    extra_link_args=link_args,
)

setup(
    name="incr-oll",
    version="0.0.1",
    description="Incremental core-guided MaxSAT solver accompanying the AAAI 2027 paper Efficient Incrementality in Core-Guided MaxSAT",
    long_description=Path(__file__).with_name("README.md").read_text(encoding="utf-8"),
    long_description_content_type="text/markdown",
    author="Josep Maria Salvia Hornos, Alexey Ignatiev, Joao Marques-Silva",
    url="https://github.com/josalhor/efficient-incremental-oll",
    license="MIT",
    keywords=["MaxSAT", "incremental solving", "core-guided optimization", "OLL"],
    classifiers=[
        "Programming Language :: C++",
        "Programming Language :: Python :: 3",
        "Operating System :: POSIX :: Linux",
        "Topic :: Scientific/Engineering :: Artificial Intelligence",
    ],
    ext_modules=[ext],
    zip_safe=False,
)
