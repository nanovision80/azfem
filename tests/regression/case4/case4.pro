// SPDX-License-Identifier: GPL-3.0-or-later

// Referência do caso 4 (DESIGN, D34): magnetostática 2D em A_z, resolvida pelo GetDP com Newton.
// Os grupos, os materiais e a fonte vêm de case4_data.pro, gerado por case4_export. Uso:
//   getdp case4.pro -msh case4.msh -solve newton -pos energy

Include "case4_data.pro";

Jacobian {
  { Name volume; Case { { Region All; Jacobian Vol; } } }
}

// Em P1, B é constante em cada triângulo, assim como J: um ponto de Gauss integra exatamente a
// rigidez, a fonte e a energia, como no AZFEM.
Integration {
  { Name one_point;
    Case { { Type Gauss; Case { { GeoElement Triangle; NumberOfPoints 1; } } } }
  }
}

Constraint {
  { Name potential; Case { { Region dirichlet; Value dirichlet_potential; } } }
}

// A = A_z e_z, com funções de base nodais; {d a} é B = rot A (DESIGN, 4.1).
FunctionSpace {
  { Name hcurl_a; Type Form1P;
    BasisFunction {
      { Name node; NameOfCoef value; Function BF_PerpendicularEdge;
        Support Domain; Entity NodesOf[All]; }
    }
    Constraint {
      { NameOfCoef value; EntityType NodesOf; NameOfConstraint potential; }
    }
  }
}

// ∫ ν ∇A·∇N − ∫ J N = 0 (DESIGN, 4.2). O GetDP monta a tangente somando ao termo ν I o termo JacNL,
// 2 dν/d(B²) B ⊗ B, e resolve (K + JacNL) dx = b − K x a cada iteração.
Formulation {
  { Name magnetostatics; Type FemEquation;
    Quantity {
      { Name a; Type Local; NameOfSpace hcurl_a; }
    }
    Equation {
      Galerkin { [ nu[{d a}] * Dof{d a}, {d a} ];
        In Domain; Jacobian volume; Integration one_point; }
      Galerkin { JacNL[ 2 * dnudb2[{d a}] * SquDyadicProduct[{d a}] * Dof{d a}, {d a} ];
        In NonLinear; Jacobian volume; Integration one_point; }
      Galerkin { [ -js[], {a} ];
        In Source; Jacobian volume; Integration one_point; }
    }
  }
}

// Newton com passo cheio, até a correção relativa ficar abaixo de 1e-12.
Resolution {
  { Name newton;
    System { { Name system; NameOfFormulation magnetostatics; } }
    Operation {
      InitSolution[system];
      IterativeLoop[100, 1e-12, 1] {
        GenerateJac[system];
        SolveJac[system];
      }
      SaveSolution[system];
    }
  }
}

// W = profundidade × ∫ w(|B|) dA (DESIGN, D38).
PostProcessing {
  { Name fields; NameOfFormulation magnetostatics;
    Quantity {
      { Name energy;
        Value { Integral { [ depth * w[{d a}] ];
          In Domain; Jacobian volume; Integration one_point; } } }
    }
  }
}

PostOperation {
  { Name energy; NameOfPostProcessing fields;
    Operation {
      Print[ energy[Domain], OnGlobal, Format Table, File "energy.txt" ];
    }
  }
}
