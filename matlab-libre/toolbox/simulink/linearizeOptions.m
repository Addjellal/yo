function o = linearizeOptions(varargin)
%LINEARIZEOPTIONS Les réglages de LINEARIZE.
%   O = LINEARIZEOPTIONS rend les réglages par défaut, et
%   LINEARIZEOPTIONS(NOM,VALEUR,...) les donne :
%      LinearizationAlgorithm  'blockbyblock' (défaut) ; 'numericalpert' et
%                              'numericalpert2' ignorent les points
%                              d'analyse et vont d'Inport en Outport
%      SampleTime              la période du résultat : -1 (défaut), celle
%                              des blocs discrets ; 0, un modèle continu ;
%                              ou un nombre positif
%      UseFullBlockNameLabels  'on' : les voies et les états portent le
%                              chemin entier de leur bloc
%      BlockReduction          'on' (défaut) : les états qui ne pèsent pas
%                              sur le transfert demandé sont retirés
%      IgnoreDiscreteStates    'on' : les états discrets sont tenus à leur
%                              valeur, et retirés
%      StoreOffsets            'struct' : INFO.Offsets porte les valeurs du
%                              point ; 'none' (défaut)
%      NumericalPertRel        la perturbation relative, 1e-5
%      RateConversionOptions   Method, 'zoh' (défaut), 'tustin' ou
%                              'prewarp', et PrewarpFrequency, en rad/s
%   UseBusSignalLabels, BatchConsistency, UseExactDelayModel,
%   AreParamsTunable, StoreAdvisor, NumericalXPert et NumericalUPert ne se
%   règlent qu'à leur valeur par défaut.
%
%   Exemple :
%      o = linearizeOptions('SampleTime', 0.1);
%      o.SampleTime                      % 0.1
%
%   Voir aussi LINEARIZE, FINDOPOPTIONS, C2D.
    o = opcond.matlibre_reglages(opcond.LinearizeOptions(), varargin{:});
end
