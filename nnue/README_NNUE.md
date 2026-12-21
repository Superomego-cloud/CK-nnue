# How the engine loads an NNUE

To load an NNUE, run the following command in this directory

```
xxd -i [filename].bin > nnue_data.h
```

and rename the array at the first line to nnue_bin.

Please also define the preferred SCALE, along with the quantization constants QA and QB. You may have to tweak nnue_eval.c if you want to use a different structure.