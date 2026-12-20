# Original mono PCM cues. Run from the repository root.
$ErrorActionPreference='Stop'
$rate=44100
$rng=[Random]::new(835)
foreach ($cue in 'tick','tock','shift','grind'){
    $duration=@{tick=.044;tock=.050;shift=.105;grind=.205}[$cue]
    $n=[int]($duration*$rate)
    $file=[IO.BinaryWriter]::new([IO.File]::Create((Join-Path $PWD "sounds/$cue.wav")))
    try {
        $file.Write([Text.Encoding]::ASCII.GetBytes('RIFF'))
        $file.Write([int](36+2*$n))
        $file.Write([Text.Encoding]::ASCII.GetBytes('WAVEfmt '))
        $file.Write([int]16)
        $file.Write([int16]1)
        $file.Write([int16]1)
        $file.Write($rate)
        $file.Write([int]($rate*2))
        $file.Write([int16]2)
        $file.Write([int16]16)
        $file.Write([Text.Encoding]::ASCII.GetBytes('data'))
        $file.Write([int](2*$n))
        $noise=0
        for($i=0;$i -lt $n;$i++){
            $t=$i/$rate
            $x=2*[Math]::PI*$t
            $noise=.6*$noise+.4*(2*$rng.NextDouble()-1)
            $env=[Math]::Min(1,[Math]::Min($t*300,($n-1-$i)/($rate*.012)))
            if ($cue -eq 'shift'){
                $sample=.31*[Math]::Sin(1040*$x)+.06*[Math]::Sin(2080*$x)
            } elseif ($cue -eq 'grind'){
                $sample=(.62*$noise+.24*[Math]::Sin((740-510*$t)*$x))*(.65+.35*[Math]::Cos(73*$x))
            } else {
                $hz=if ($cue -eq 'tick'){1580}else{980}
                $sample=(.38*[Math]::Sin($hz*$x)+.14*[Math]::Sin(2.34*$hz*$x)+.38*$noise)*[Math]::Exp(-122*$t)
            }
            $file.Write([int16](32767*$sample*$env))
        }
    } finally {$file.Dispose()}
}
