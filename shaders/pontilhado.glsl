// Um valor fixo de 0 a 1 para cada pixel da tela, bem espalhado. O 3D e o
// impostor usam o mesmo: na troca, cada pixel fica com um ou com o outro.
float pontilhado() {
    return fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
}
