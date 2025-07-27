export declare class Example {
  name: string;
  id: number;
  // tags: string[];
  // constructor(name: string, id: number, tags: string[]);
  constructor(name: string, id: number);
  toBinary: () => Uint8Array;
  static fromBinary: (data: Uint8Array) => Example;
}
