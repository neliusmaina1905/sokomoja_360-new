// models/CessPayment.js
import mongoose from 'mongoose';
const { Schema } = mongoose;

const CessPaymentSchema = new Schema({
  county:      { type: String, required: true },
  cessType:    { type: String, required: true }, // e.g. “Agricultural Cess”
  amount:      { type: Number, required: true },
  paymentRef:  { type: String },
  paidAt:      { type: Date },
  status:      { type: String, enum: ['pending','paid'], default: 'pending' },
  createdBy:   { type: Schema.Types.ObjectId, ref: 'User', required: true },
}, { timestamps: true });

export default mongoose.models.CessPayment 
  || mongoose.model('CessPayment', CessPaymentSchema);
