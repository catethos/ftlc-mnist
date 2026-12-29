"""Specialize the verified FTLC reference. Each basis is a local pixel expression."""
from pathlib import Path
import subprocess, sys

here = Path(__file__).resolve().parent
base = (here.parent / 'cranmer.hpp').read_text()
terms = ['a[i]*v[j]', 'v[j]*128', 'a[i]*a[i]*v[j]/256', 'v[j]*std::abs(v[j])',
         'v[j]*v[j]', 'a[i]*std::abs(v[j])', 'a[i]*v[j]*(x-14)/8',
         'a[i]*v[j]*(y-14)/8', 'v[j]*(v[2]+v[5])', 'a[i]*v[j]*(j<2)',
         'a[i]*v[j]*(j==2)', 'a[i]*v[j]*(j==5)', 'a[i]*v[j]*(j==3||j==4)',
         'g[j%2][i]*g[j%2][i]', 'g[0][i]*g[1][i]', 'a[i]*g[j%2][i]',
         'a[i]*g[0][i]', 'a[i]*g[1][i]', 'a[i]*v[2]', 'a[i]*v[5]',
         'a[i]*v[3]', 'v[j]*std::abs(g[0][i])', 'v[j]*std::abs(g[1][i])',
         'a[i]*v[j]*((x-14)*(x-14)+(y-14)*(y-14))/64',
         'v[j]*g[0][i]', 'v[j]*g[1][i]', 'a[i]*a[i]', 'a[i]*128',
         'j<2?0:g[j%2][i]*g[j/2-1][i]', 'a[i]*v[j]*(x-14)*(y-14)/32']

def specialize(expr, aligned):
    code = base.replace('double z=a[i]*v[j];','double z='+expr+';')
    if aligned==2:
        code = code.replace('const double* a,double* f) const {', """const double* input,double* f) const {
        double m=0,X=0,Y=0,Q=0,R=0,a[784];
        for(int i=0;i<784;i++) {
            int x=i%28-14,y=i/28-14;
            double p=input[i];
            m+=p; X+=x*p; Y+=y*p; Q+=x*y*p; R+=y*y*p;
        }
        double slope=0.5*(m*Q-X*Y)/(m*R-Y*Y+1e-20);
        for(int i=0;i<784;i++) {
            double x=i%28+slope*(i/28-Y/(m+1e-20)-14);
            int j=i/28*28+int(x);
            a[i]=x<0||x>=27?0:input[j]+(x-int(x))*(input[j+1]-input[j]);
        }""")
    if aligned==1:
        # Correct horizontal position and slant by rotating Fourier coefficients.
        code = code.replace('double g[2][784];','double g[2][784],m=0,X=0,Y=0,Q=0,R=0;')
        code = code.replace('g[0][i]=diff', '''int x=i%28-14,y=i/28-14;
            m+=a[i]; X+=x*a[i]; Y+=y*a[i]; Q+=x*y*a[i]; R+=y*y*a[i];
            g[0][i]=diff''')
        code = code.replace('// Real part', '''double slope=(m*Q-X*Y)/(m*R-Y*Y+1e-20);
        for(int y=0;y<28;y++) for(int k=1;k<4;k++) {
            double t=-6.283185307179586*k*(X/(m+1e-20)+0.6*slope*(y-14-Y/(m+1e-20)))/54;
            double u=std::cos(t),v=std::sin(t);
            for(int j=0;j<6;j++) {
                double p=r[k][j][y],q=b[k][j][y];
                r[k][j][y]=p*u-q*v;
                b[k][j][y]=p*v+q*u;
            }
        }
        // Real part''')
    return code

if __name__ == '__main__':
    for aligned in map(int,sys.argv[2:]):
        funcs = '\n'.join(f'case {i}: z={t}; break;' for i,t in enumerate(terms))
        code = specialize('0; switch(term){'+funcs+'}',aligned)
        code = code.replace('struct Cranmer {','struct Cranmer {\n    int term;')
        Path('basis.hpp').write_text(code)
        subprocess.run([sys.argv[1],'-O3','-I','.',here/'basis.cpp','-o','basis'],check=True)
        subprocess.run(['./basis',str(len(terms)),f'basis{aligned}.bin',str(30000 if aligned==2 else 0)],check=True)
