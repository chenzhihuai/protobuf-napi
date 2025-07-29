export declare class Example {
  name?: string;
  i32?: number;
  i64?: bigint;
  ui32?: number;
  ui64?: bigint;
  fi32?: number;
  fi64?: bigint;
  sfi32?: number;
  sfi64?: bigint;
  f32?: number;
  f64?: number;
  b?: boolean;
  bin?: Uint8Array;
  nested?: Example_Nested;
  select?: {
    case: "sX";
    value: string;
  } | {
    case: "i_x";
    value: number;
  } | {
    case: undefined;
    value: undefined;
  }
  // tags: string[];
  // constructor(name: string, id: number, tags: string[]);
  constructor(
    name?: string,
    i32?: number,
    i64?: bigint,
    ui32?: number,
    ui64?: bigint,
    fi32?: number,
    fi64?: bigint,
    sfi32?: number,
    sfi64?: bigint,
    f32?: number,
    f64?: number,
    b?: boolean,
    bin?: Uint8Array,
    nested?: Example_Nested,
  );
  toBinary: () => Uint8Array;
  static fromBinary: (data: Uint8Array) => Example;
}

export declare class Example_Nested {
  name?: string;
  constructor(name?: string);
  toBinary: () => Uint8Array;
  static fromBinary: (data: Uint8Array) => Example;
}